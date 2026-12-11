//===-- TMS340COFFObjectWriter.cpp - TI COFF writer -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340COFFDebug.h"
#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallString.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/MC/MCAssembler.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCObjectWriter.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/MCSymbolELF.h"
#include "llvm/MC/MCValue.h"
#include "llvm/Support/EndianStream.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Support/Path.h"
#include <algorithm>
#include <array>

using namespace llvm;

namespace {
constexpr uint16_t FileMagic = 0x0090;
// File and code-section flags emitted by TI GSPA 5.01.
constexpr uint16_t FileFlags34010 = 0x0110;
constexpr uint16_t FileFlags34020 = 0x0120;
constexpr uint16_t TextSection = 0x0420;
constexpr uint16_t DataSection = 0x0040;
constexpr uint16_t BSSSection = 0x0080;
constexpr uint32_t FileHeaderSize = 20;
constexpr uint32_t SectionHeaderSize = 40;
constexpr uint32_t SymbolSize = 18;
constexpr uint32_t RelocationSize = 10;
constexpr uint32_t LineNumberSize = 6;
constexpr uint16_t RelWord = 0x0010;
constexpr uint16_t RelLong = 0x0011;
constexpr uint16_t OnesComplementLong = 0x0018;
constexpr uint16_t RelativeWord = 0x0019;
constexpr uint16_t InternalRelocation = 0xffff;
constexpr uint8_t ExternalSymbol = 2;
constexpr uint8_t StaticSymbol = 3;
constexpr uint8_t FileSymbol = 103;

class TMS340COFFObjectWriter final : public MCObjectWriter {
  struct Relocation {
    const MCSymbol *Target;
    SMLoc Loc;
    uint32_t Address;
    uint16_t Type;
    uint16_t SymbolIndex;
  };

  struct LineNumber {
    uint32_t Value;
    uint16_t Number;
    size_t Function = 0;
  };

  struct Section {
    const MCSection *MC;
    uint32_t Size;
    uint32_t FileOffset;
    uint16_t Flags;
    uint32_t RelocationOffset = 0;
    uint32_t LineOffset = 0;
    SmallVector<LineNumber, 0> Lines{};
  };

  struct Symbol {
    StringRef Name;
    uint32_t StringOffset;
    uint32_t Value;
    int16_t SectionNumber;
    uint8_t Storage;
    const MCSymbol *MC = nullptr;
    uint16_t Type = 0;
    std::array<uint8_t, SymbolSize> Aux{};
  };

  raw_pwrite_stream &OS;
  support::endian::Writer W;
  const uint16_t FileFlags;
  DenseMap<const MCSymbol *, int8_t> SymbolBitOffsets;
  DenseSet<const MCSymbol *> OptionalImports;
  DenseSet<const MCSection *> CacheAlignedSections;
  SmallVector<TMS340::COFFDebugRecord, 0> DebugRecords;

  DenseMap<const MCSection *, SmallVector<Relocation, 4>> Relocations;

  bool setStringOffset(Symbol &Sym, SmallString<128> &Strings) const;
  bool resolveDebugValue(const TMS340::COFFDebugRecord &Record,
                         ArrayRef<Section> Sections, Symbol &Sym) const;
  bool collectDebugSymbols(MutableArrayRef<Section> Sections,
                           SmallVectorImpl<Symbol> &Symbols,
                           SmallString<128> &Strings) const;
  bool collectSymbols(ArrayRef<Section> Sections, ArrayRef<Symbol> Debug,
                      SmallVectorImpl<Symbol> &Symbols,
                      SmallString<128> &Strings) const;
  bool bindRelocations(MutableArrayRef<Section> Sections,
                       ArrayRef<Symbol> Debug, ArrayRef<Symbol> Symbols,
                       uint64_t &Offset);
  bool bindLineNumbers(MutableArrayRef<Section> Sections,
                       MutableArrayRef<Symbol> Debug, uint64_t &Offset);
  void writeLineNumbers(ArrayRef<Section> Sections);
  void writeSectionHeader(const Section &Sec);
  void writeRelocations(ArrayRef<Section> Sections);
  void writeSymbol(const Symbol &Sym, bool HasAux);
  void writeSymbols(ArrayRef<Section> Sections, ArrayRef<Symbol> Debug,
                    ArrayRef<Symbol> Symbols, StringRef Strings);

public:
  TMS340COFFObjectWriter(raw_pwrite_stream &OS, bool IsTMS34020)
      : OS(OS), W(OS, llvm::endianness::little),
        FileFlags(IsTMS34020 ? FileFlags34020 : FileFlags34010) {}

  void recordRelocation(const MCFragment &F, const MCFixup &Fixup,
                        MCValue Target, uint64_t &FixedValue) override;
  void reset() override;
  std::optional<uint64_t> getSymbolBitAddress(const MCSymbol &Sym) const;
  void setSymbolBitOffset(const MCSymbol &Sym, int8_t Offset);
  void setOptionalImport(const MCSymbol &Sym);
  void setCacheAlignment(const MCSection &Sec);
  void appendDebugRecords(ArrayRef<TMS340::COFFDebugRecord> Records);
  int64_t getAddressDifference(int64_t ByteDifference, const MCSymbol &A,
                               const MCSymbol &B) const override;
  uint64_t writeObject() override;
};
} // namespace

void TMS340COFFObjectWriter::recordRelocation(const MCFragment &F,
                                              const MCFixup &Fixup,
                                              MCValue Target,
                                              uint64_t &FixedValue) {
  const MCFixupKind Kind = Fixup.getKind();
  uint16_t Type;
  switch (Kind) {
  case FK_Data_2:
    Type = RelWord;
    break;
  case FK_Data_4:
  case TMS340::fixup_tms340_bitaddr32:
    Type = RelLong;
    break;
  case TMS340::fixup_tms340_complement32:
    Type = OnesComplementLong;
    break;
  case TMS340::fixup_tms340_rel16:
  case TMS340::fixup_tms340_rel16_relax:
    Type = RelativeWord;
    break;
  default:
    if (!TMS340::isPackedFieldFixup(Kind)) {
      Asm->reportError(Fixup.getLoc(), "TI COFF relocation is unsupported");
      return;
    }
    Type = RelLong;
    break;
  }
  const MCSymbol *Symbol = Target.getAddSym();
  const MCSection *Section = F.getParent();
  if (!Symbol || Target.getSubSym() || Target.getSpecifier()) {
    Asm->reportError(Fixup.getLoc(),
                     "TI COFF relocation requires one symbol and an addend");
    return;
  }
  const uint64_t Offset = Asm->getFragmentOffset(F) + Fixup.getOffset();
  if (Offset > UINT32_MAX / 8) {
    Asm->reportError(Fixup.getLoc(),
                     "TI COFF relocation address exceeds 32 bits");
    return;
  }

  FixedValue = Target.getConstant();
  if (Symbol->isInSection()) {
    auto Address = getSymbolBitAddress(*Symbol);
    if (!Address) {
      Asm->reportError(Fixup.getLoc(), "invalid TI COFF relocation symbol");
      return;
    }
    FixedValue += *Address;
  }
  if (Type == RelativeWord) {
    // The linker adjusts this displacement by the relative movement of
    // the sections. PC' points just past the relocated word.
    FixedValue -= (Offset + 2) * 8;
    const int64_t Bits = static_cast<int64_t>(FixedValue);
    if (Bits % 16) {
      Asm->reportError(Fixup.getLoc(),
                       "branch target must be aligned to 16 bits");
      return;
    }
    if (!isInt<16>(Bits / 16)) {
      Asm->reportError(
          Fixup.getLoc(),
          "relative jump displacement does not fit signed 16 bits");
      return;
    }
  } else {
    const unsigned Width = Type == RelWord ? 16 : 32;
    if (!isUIntN(Width, FixedValue) &&
        !isIntN(Width, static_cast<int64_t>(FixedValue))) {
      Asm->reportError(Fixup.getLoc(),
                       "TI COFF relocation addend is out of range");
      return;
    }
  }
  if (TMS340::isPackedFieldFixup(Kind) &&
      Kind >= TMS340::fixup_tms340_field32_cont)
    return; // The first fixup owns the relocation.
  OptionalImports.erase(Symbol);
  const unsigned Shift =
      TMS340::isPackedFieldFixup(Kind) ? TMS340::getPackedFieldShift(Kind) : 0;
  Relocations[Section].push_back({Symbol, Fixup.getLoc(),
                                  static_cast<uint32_t>(Offset * 8 + Shift),
                                  Type, 0});
}

void TMS340COFFObjectWriter::reset() {
  Relocations.clear();
  SymbolBitOffsets.clear();
  OptionalImports.clear();
  CacheAlignedSections.clear();
  DebugRecords.clear();
  MCObjectWriter::reset();
}

uint64_t TMS340COFFObjectWriter::writeObject() {
  SmallVector<Section, 4> Sections;
  for (const MCSection &Sec : *Asm) {
    const unsigned Type = static_cast<const MCSectionELF &>(Sec).getType();
    const bool IsBSS = Type == ELF::SHT_NOBITS;
    if (!IsBSS && Type != ELF::SHT_PROGBITS) {
      Asm->reportError(SMLoc(), "section type is unsupported in TI COFF");
      return 0;
    }
    const StringRef Name = Sec.getName();
    if (Name.size() > 8) {
      Asm->reportError(SMLoc(),
                       Twine("TI COFF section name exceeds 8 bytes: ") + Name);
      return 0;
    }
    uint64_t Size = Asm->getSectionAddressSize(Sec);
    if (Size > UINT32_MAX / 8 - 1) {
      Asm->reportError(SMLoc(), "TI COFF section size exceeds 32 bits");
      return 0;
    }
    uint16_t Flags = IsBSS          ? BSSSection
                     : Sec.isText() ? TextSection
                                    : DataSection;
    if (IsBSS && Sec.getAlign() == Align(4))
      Flags |= 0x0500; // TI COFF alignment for a 32-bit BSS boundary.
    if (CacheAlignedSections.contains(&Sec)) {
      // 0x0800 requests blocking; 0x0100/0x0200 encodes the CPU cache size.
      const bool IsTMS34020 = FileFlags == FileFlags34020;
      Flags = (Flags & ~0x0700) | (IsTMS34020 ? 0x0a00 : 0x0900);
    }
    Sections.push_back(
        {&Sec, static_cast<uint32_t>(alignTo(Size, 2)), 0, Flags});
  }
  if (Sections.size() > INT16_MAX) {
    Asm->reportError(SMLoc(), "too many TI COFF sections");
    return 0;
  }

  // Appendix A.1 puts standard sections before named sections.
  llvm::stable_sort(Sections, [](const Section &A, const Section &B) {
    auto Order = [](StringRef Name) {
      if (Name == ".text")
        return 0;
      if (Name == ".data")
        return 1;
      return Name == ".bss" ? 2 : 3;
    };
    return Order(A.MC->getName()) < Order(B.MC->getName());
  });
  uint64_t Offset = FileHeaderSize + Sections.size() * SectionHeaderSize;
  for (Section &Sec : Sections) {
    if (!Sec.Size || (Sec.Flags & BSSSection))
      continue;
    Sec.FileOffset = Offset;
    Offset += Sec.Size;
    if (Offset > UINT32_MAX) {
      Asm->reportError(SMLoc(), "TI COFF file offset exceeds 32 bits");
      return 0;
    }
  }
  SmallVector<Symbol, 16> Symbols;
  SmallVector<Symbol, 0> Debug;
  SmallString<128> Strings;
  if (!collectDebugSymbols(Sections, Debug, Strings) ||
      !collectSymbols(Sections, Debug, Symbols, Strings) ||
      !bindRelocations(Sections, Debug, Symbols, Offset) ||
      !bindLineNumbers(Sections, Debug, Offset))
    return 0;

  const uint64_t NumSymbols =
      2 * (Sections.size() + FileNames.size() + Debug.size()) + Symbols.size();
  const uint64_t StringSize = Strings.empty() ? 0 : 4 + Strings.size();
  if (Offset + NumSymbols * SymbolSize + StringSize > UINT32_MAX) {
    Asm->reportError(SMLoc(),
                     "TI COFF symbol table exceeds the file size limit");
    return 0;
  }
  uint64_t Start = OS.tell();

  // TI TMS34010 Assembly Language Tools User's Guide, Appendix A.
  W.write<uint16_t>(FileMagic);
  W.write<uint16_t>(Sections.size());
  W.write<uint32_t>(0); // Timestamp.
  W.write<uint32_t>(NumSymbols ? Offset : 0);
  W.write<uint32_t>(NumSymbols);
  W.write<uint16_t>(0); // Relocatable objects omit the optional header.
  W.write<uint16_t>(FileFlags);

  for (const Section &Sec : Sections)
    writeSectionHeader(Sec);
  for (const Section &Sec : Sections) {
    if (!Sec.FileOffset)
      continue;
    Asm->writeSectionData(OS, Sec.MC);
    OS.write_zeros(Sec.Size - Asm->getSectionFileSize(*Sec.MC));
  }
  writeRelocations(Sections);
  writeLineNumbers(Sections);
  writeSymbols(Sections, Debug, Symbols, Strings);
  return OS.tell() - Start;
}

bool TMS340COFFObjectWriter::setStringOffset(Symbol &Sym,
                                             SmallString<128> &Strings) const {
  if (Sym.Name.size() <= 8)
    return true;
  if (Strings.size() + Sym.Name.size() + 5 > UINT32_MAX) {
    Asm->reportError(SMLoc(), "TI COFF string table exceeds 32 bits");
    return false;
  }
  Sym.StringOffset = 4 + Strings.size();
  Strings.append(Sym.Name);
  Strings.push_back(0);
  return true;
}

bool TMS340COFFObjectWriter::resolveDebugValue(
    const TMS340::COFFDebugRecord &Record, ArrayRef<Section> Sections,
    Symbol &Sym) const {
  MCValue Value;
  if (!Record.Value->evaluateAsValue(Value, *Asm) || Value.getSubSym() ||
      Value.getSpecifier()) {
    Asm->reportError(Record.Loc, "invalid TI COFF debug expression");
    return false;
  }

  uint64_t Bits = Value.getConstant();
  Sym.SectionNumber = -1;
  if (const MCSymbol *Base = Value.getAddSym()) {
    if (Base->isInSection()) {
      const auto *Sec = llvm::find_if(Sections, [&](const Section &S) {
        return S.MC == &Base->getSection();
      });
      auto Address = getSymbolBitAddress(*Base);
      if (Sec == Sections.end() || !Address) {
        Asm->reportError(Record.Loc, "invalid TI COFF debug symbol address");
        return false;
      }
      Bits += *Address;
      Sym.SectionNumber = std::distance(Sections.begin(), Sec) + 1;
    } else if (Base->isUndefined()) {
      Sym.SectionNumber = 0;
    }
    if (Sym.Name == Base->getName() &&
        (Sym.Storage == TMS340::C_EXT || Sym.Storage == TMS340::C_STAT))
      Sym.MC = Base;
  }
  if (!isUInt<32>(Bits) &&
      (Sym.SectionNumber > 0 || !isInt<32>(static_cast<int64_t>(Bits)))) {
    Asm->reportError(Record.Loc, "TI COFF debug value exceeds 32 bits");
    return false;
  }
  Sym.Value = Bits;
  return true;
}

bool TMS340COFFObjectWriter::collectDebugSymbols(
    MutableArrayRef<Section> Sections, SmallVectorImpl<Symbol> &Symbols,
    SmallString<128> &Strings) const {
  using namespace TMS340;
  using Kind = COFFDebugRecord::Kind;
  if (DebugRecords.empty())
    return true;

  SmallVector<size_t> Positions(DebugRecords.size(), 0);
  DenseMap<StringRef, size_t> Tags;
  const size_t First = 2 * FileNames.size();
  auto Index = [&](size_t Pos) { return First + 2 * Pos; };
  for (auto [I, R] : llvm::enumerate(DebugRecords)) {
    Positions[I] = Symbols.size();
    if (R.RecordKind == Kind::Line)
      continue;

    Symbol Sym{R.Name, 0, 0, -2, R.Storage};
    Sym.Type = R.Type;
    if (R.Value && !resolveDebugValue(R, Sections, Sym))
      return false;
    if (R.RecordKind == Kind::Tag &&
        !Tags.try_emplace(R.Name, Symbols.size()).second) {
      Asm->reportError(R.Loc, Twine("duplicate TI COFF debug tag: ") + R.Name);
      return false;
    }
    Symbols.push_back(Sym);
  }

  auto Get = [&](size_t I) -> Symbol & { return Symbols[Positions[I]]; };
  for (auto [I, R] : llvm::enumerate(DebugRecords)) {
    if (R.RecordKind == Kind::Line) {
      const int16_t Number = Get(R.Related).SectionNumber;
      Symbol Address{};
      if (!resolveDebugValue(R, Sections, Address))
        return false;
      if (Number <= 0 || static_cast<size_t>(Number) > Sections.size() ||
          (Address.SectionNumber != -1 && Address.SectionNumber != Number)) {
        Asm->reportError(
            R.Loc, "TI COFF line address must be in its function section");
        return false;
      }
      Sections[Number - 1].Lines.push_back({Address.Value, R.LineNumber});
      uint8_t *Count = Get(R.Related).Aux.data() + 6;
      support::endian::write16le(Count, support::endian::read16le(Count) + 1);
      continue;
    }

    Symbol &Sym = Get(I);
    uint8_t *Aux = Sym.Aux.data();
    using support::endian::write16le;
    using support::endian::write32le;
    switch (R.RecordKind) {
    case Kind::Symbol:
    case Kind::Member:
      if (!R.TagName.empty()) {
        auto Tag = Tags.find(R.TagName);
        if (Tag == Tags.end()) {
          Asm->reportError(R.Loc,
                           Twine("unknown TI COFF debug tag: ") + R.TagName);
          return false;
        }
        write32le(Aux, Index(Tag->second));
      }
      write16le(Aux + 4, R.Size);
      for (auto [D, Dimension] : llvm::enumerate(R.Dimensions))
        write16le(Aux + 8 + 2 * D, Dimension);
      break;
    case Kind::FunctionBegin: {
      Sym.Name = ".bf";
      Sym.Storage = C_FCN;
      write16le(Aux + 4, R.LineNumber);
      Symbol &Function = Get(R.Related);
      const int16_t Number = Function.SectionNumber;
      if (Number <= 0 || static_cast<size_t>(Number) > Sections.size() ||
          Number != Sym.SectionNumber) {
        Asm->reportError(R.Loc,
                         "TI COFF function must be in its .func section");
        return false;
      }
      Sections[Number - 1].Lines.push_back(
          {static_cast<uint32_t>(Index(Positions[R.Related])), 0,
           Positions[R.Related]});
      break;
    }
    case Kind::FunctionEnd: {
      Sym.Name = ".ef";
      Sym.Storage = C_FCN;
      Symbol &Begin = Get(R.Related);
      Symbol &Function = Get(DebugRecords[R.Related].Related);
      if (Sym.SectionNumber != Function.SectionNumber ||
          Sym.Value < Function.Value) {
        Asm->reportError(R.Loc, "invalid TI COFF debug function extent");
        return false;
      }
      write16le(Aux + 4, R.LineNumber);
      // GSPA 5.01 stores the .endfunc frame fields in the .bf auxiliary record.
      write32le(Begin.Aux.data(), R.RegisterMask);
      write32le(Begin.Aux.data() + 8, R.FrameSize);
      write32le(Function.Aux.data() + 4, Sym.Value - Function.Value);
      write32le(Function.Aux.data() + 12, Index(Positions[I] + 1));
      write32le(Begin.Aux.data() + 12, Index(Positions[I] + 1));
      break;
    }
    case Kind::BlockBegin:
      Sym.Name = ".bb";
      Sym.Storage = C_BLOCK;
      write16le(Aux + 4, R.LineNumber);
      break;
    case Kind::BlockEnd: {
      Sym.Name = ".eb";
      Sym.Storage = C_BLOCK;
      Symbol &Begin = Get(R.Related);
      if (Sym.SectionNumber != Begin.SectionNumber || Sym.Value < Begin.Value) {
        Asm->reportError(R.Loc, "invalid TI COFF debug block extent");
        return false;
      }
      write16le(Aux + 4, R.LineNumber);
      write32le(Begin.Aux.data() + 12, Index(Positions[I] + 1));
      break;
    }
    case Kind::Tag:
      write16le(Aux + 4, R.Size);
      break;
    case Kind::EndTag: {
      Sym.Name = ".eos";
      Sym.Storage = C_EOS;
      const auto &Tag = DebugRecords[R.Related];
      Sym.Type = Tag.Type;
      write32le(Aux, Index(Positions[R.Related]));
      write16le(Aux + 4, Tag.Size);
      write32le(Get(R.Related).Aux.data() + 12, Index(Positions[I] + 1));
      break;
    }
    case Kind::Line:
      llvm_unreachable("line records are stored in the section line table");
    }
    if (!setStringOffset(Sym, Strings))
      return false;
  }
  return true;
}

bool TMS340COFFObjectWriter::collectSymbols(ArrayRef<Section> Sections,
                                            ArrayRef<Symbol> Debug,
                                            SmallVectorImpl<Symbol> &Symbols,
                                            SmallString<128> &Strings) const {
  DenseSet<const MCSymbol *> Described;
  for (const Symbol &Sym : Debug)
    if (Sym.MC)
      Described.insert(Sym.MC);
  DenseMap<const MCSection *, int16_t> SectionNumbers;
  for (auto [Index, Sec] : llvm::enumerate(Sections))
    SectionNumbers[Sec.MC] = Index + 1;
  for (const MCSymbol &Base : Asm->symbols()) {
    const auto &Sym = static_cast<const MCSymbolELF &>(Base);
    // The COFF section records already describe these symbols.
    if (Sym.isTemporary() || Sym.getType() == ELF::STT_SECTION ||
        OptionalImports.contains(&Sym) || Described.contains(&Sym))
      continue;
    const unsigned Binding = Sym.getBinding();
    if ((Binding != ELF::STB_LOCAL && Binding != ELF::STB_GLOBAL) ||
        Sym.isCommon()) {
      Asm->reportError(SMLoc(),
                       Twine("unsupported TI COFF symbol: ") + Sym.getName());
      return false;
    }

    const bool InSection = Sym.isInSection();
    int16_t Number = Sym.isAbsolute() ? -1 : 0;
    uint64_t Value = 0;
    if (InSection) {
      Number = SectionNumbers.lookup(&Sym.getSection());
      auto Address = getSymbolBitAddress(Sym);
      if (!Number || !Address || !isUInt<32>(*Address)) {
        Asm->reportError(SMLoc(), Twine("invalid TI COFF symbol address: ") +
                                      Sym.getName());
        return false;
      }
      Value = *Address;
    } else if (Sym.isAbsolute()) {
      if (!Asm->getSymbolOffset(Sym, Value) ||
          (!isUInt<32>(Value) && !isInt<32>(static_cast<int64_t>(Value)))) {
        Asm->reportError(SMLoc(), Twine("invalid TI COFF absolute symbol: ") +
                                      Sym.getName());
        return false;
      }
    }

    uint8_t Storage = Binding == ELF::STB_GLOBAL || Sym.isUndefined()
                          ? ExternalSymbol
                          : StaticSymbol;
    Symbol Entry{Sym.getName(), 0,       static_cast<uint32_t>(Value),
                 Number,        Storage, &Sym};
    if (!setStringOffset(Entry, Strings))
      return false;
    Symbols.push_back(Entry);
  }
  std::stable_partition(Symbols.begin(), Symbols.end(), [](const Symbol &Sym) {
    return Sym.Storage == StaticSymbol;
  });
  return true;
}

void TMS340COFFObjectWriter::writeSymbol(const Symbol &Sym, bool HasAux) {
  if (Sym.StringOffset) {
    W.write<uint32_t>(0);
    W.write<uint32_t>(Sym.StringOffset);
  } else {
    OS << Sym.Name;
    OS.write_zeros(8 - Sym.Name.size());
  }
  W.write<uint32_t>(Sym.Value);
  W.write<int16_t>(Sym.SectionNumber);
  W.write<uint16_t>(Sym.Type);
  W.write<uint8_t>(Sym.Storage);
  W.write<uint8_t>(HasAux);
}

void TMS340COFFObjectWriter::writeSymbols(ArrayRef<Section> Sections,
                                          ArrayRef<Symbol> Debug,
                                          ArrayRef<Symbol> Symbols,
                                          StringRef Strings) {
  for (auto [Index, Entry] : llvm::enumerate(FileNames)) {
    // A.7.5 links the file symbols into a circular list.
    uint32_t Next = Index + 1 == FileNames.size() ? 0 : (Index + 1) * 2;
    writeSymbol({".file", 0, Next, -2, FileSymbol}, true);
    StringRef Name =
        sys::path::filename(Entry.first, sys::path::Style::windows_backslash)
            .take_front(14);
    OS << Name;
    OS.write_zeros(SymbolSize - Name.size());
  }
  for (const Symbol &Sym : Debug) {
    writeSymbol(Sym, true);
    OS.write(reinterpret_cast<const char *>(Sym.Aux.data()), Sym.Aux.size());
  }
  for (auto [Index, Sec] : llvm::enumerate(Sections)) {
    writeSymbol({Sec.MC->getName(), 0, 0, static_cast<int16_t>(Index + 1),
                 StaticSymbol},
                true);
    W.write<uint32_t>(Sec.Size * 8);
    W.write<uint16_t>(Relocations[Sec.MC].size());
    W.write<uint16_t>(Sec.Lines.size());
    OS.write_zeros(SymbolSize - 8);
  }
  for (const Symbol &Sym : Symbols)
    writeSymbol(Sym, false);
  if (!Strings.empty()) {
    W.write<uint32_t>(4 + Strings.size());
    OS << Strings;
  }
}

bool TMS340COFFObjectWriter::bindRelocations(MutableArrayRef<Section> Sections,
                                             ArrayRef<Symbol> Debug,
                                             ArrayRef<Symbol> Symbols,
                                             uint64_t &Offset) {
  if (Relocations.empty())
    return true;
  DenseMap<const MCSection *, uint32_t> SectionIndices;
  DenseMap<const MCSymbol *, uint32_t> SymbolIndices;
  uint32_t Next = 2 * FileNames.size();
  for (const Symbol &Sym : Debug) {
    if (Sym.MC)
      SymbolIndices[Sym.MC] = Next;
    Next += 2;
  }
  for (const Section &Sec : Sections) {
    SectionIndices[Sec.MC] = Next;
    Next += 2;
  }
  for (const Symbol &Sym : Symbols)
    SymbolIndices[Sym.MC] = Next++;

  for (Section &Sec : Sections) {
    auto &Entries = Relocations[Sec.MC];
    if (Entries.empty())
      continue;
    if (Entries.size() > UINT16_MAX ||
        Offset + RelocationSize * Entries.size() > UINT32_MAX) {
      Asm->reportError(SMLoc(),
                       "TI COFF relocation table exceeds its size limit");
      return false;
    }
    Sec.RelocationOffset = Offset;
    Offset += RelocationSize * Entries.size();
    for (Relocation &R : Entries) {
      const auto &Sym = static_cast<const MCSymbolELF &>(*R.Target);
      uint32_t Index = UINT32_MAX;
      if (Sym.isInSection() && Sym.getBinding() == ELF::STB_LOCAL) {
        if (&Sym.getSection() == Sec.MC) {
          R.SymbolIndex = InternalRelocation;
          continue;
        }
        Index = SectionIndices.lookup(&Sym.getSection());
      } else if (auto Entry = SymbolIndices.find(&Sym);
                 Entry != SymbolIndices.end()) {
        Index = Entry->second;
      }
      if (Index >= InternalRelocation) {
        Asm->reportError(R.Loc,
                         "TI COFF relocation symbol index is out of range");
        return false;
      }
      R.SymbolIndex = Index;
    }
  }
  return true;
}

bool TMS340COFFObjectWriter::bindLineNumbers(MutableArrayRef<Section> Sections,
                                             MutableArrayRef<Symbol> Debug,
                                             uint64_t &Offset) {
  for (Section &Sec : Sections) {
    if (Sec.Lines.empty())
      continue;
    if (Sec.Lines.size() > UINT16_MAX ||
        Offset + LineNumberSize * Sec.Lines.size() > UINT32_MAX) {
      Asm->reportError(SMLoc(), "TI COFF line table exceeds its size limit");
      return false;
    }
    Sec.LineOffset = Offset;
    for (const LineNumber &Line : Sec.Lines) {
      if (!Line.Number)
        support::endian::write32le(Debug[Line.Function].Aux.data() + 8, Offset);
      Offset += LineNumberSize;
    }
  }
  return true;
}

void TMS340COFFObjectWriter::writeLineNumbers(ArrayRef<Section> Sections) {
  for (const Section &Sec : Sections) {
    for (const LineNumber &Line : Sec.Lines) {
      W.write<uint32_t>(Line.Value);
      W.write<uint16_t>(Line.Number);
    }
  }
}

void TMS340COFFObjectWriter::writeRelocations(ArrayRef<Section> Sections) {
  for (const Section &Sec : Sections) {
    for (const Relocation &R : Relocations[Sec.MC]) {
      W.write<uint32_t>(R.Address);
      W.write<uint16_t>(R.SymbolIndex);
      W.write<uint16_t>(0); // Reserved.
      W.write<uint16_t>(R.Type);
    }
  }
}

void TMS340COFFObjectWriter::writeSectionHeader(const Section &Sec) {
  StringRef Name = Sec.MC->getName();
  OS << Name;
  OS.write_zeros(8 - Name.size());
  OS.write_zeros(8); // Physical and virtual addresses.
  W.write<uint32_t>(Sec.Size * 8);
  W.write<uint32_t>(Sec.FileOffset);
  W.write<uint32_t>(Sec.RelocationOffset);
  W.write<uint32_t>(Sec.LineOffset);
  W.write<uint16_t>(Relocations[Sec.MC].size());
  W.write<uint16_t>(Sec.Lines.size());
  W.write<uint16_t>(Sec.Flags);
  OS.write_zeros(2); // Reserved byte and memory page.
}

int64_t TMS340COFFObjectWriter::getAddressDifference(int64_t ByteDifference,
                                                     const MCSymbol &A,
                                                     const MCSymbol &B) const {
  if (A.isVariable() || B.isVariable()) {
    auto AddressA = getSymbolBitAddress(A);
    auto AddressB = getSymbolBitAddress(B);
    if (AddressA && AddressB)
      return *AddressA - *AddressB;
  }
  return ByteDifference * 8 + SymbolBitOffsets.lookup(&A) -
         SymbolBitOffsets.lookup(&B);
}

std::optional<uint64_t>
TMS340COFFObjectWriter::getSymbolBitAddress(const MCSymbol &Sym) const {
  const MCSymbol *Base = &Sym;
  int64_t Addend = 0;
  if (Sym.isVariable()) {
    MCValue Value;
    if (!Sym.getVariableValue()->evaluateAsValue(Value, *Asm) ||
        Value.getSubSym() || !Value.getAddSym() || Value.getSpecifier())
      return std::nullopt;
    Base = Value.getAddSym();
    Addend = Value.getConstant();
  }
  uint64_t Offset;
  if (!Asm->getSymbolOffset(*Base, Offset) || Offset > UINT32_MAX / 8)
    return std::nullopt;
  return Offset * 8 + SymbolBitOffsets.lookup(Base) + Addend;
}

std::optional<uint64_t>
llvm::getTMS340COFFSymbolBitAddress(const MCObjectWriter &Writer,
                                    const MCSymbol &Sym) {
  return static_cast<const TMS340COFFObjectWriter &>(Writer)
      .getSymbolBitAddress(Sym);
}

void TMS340COFFObjectWriter::setSymbolBitOffset(const MCSymbol &Sym,
                                                int8_t Offset) {
  SymbolBitOffsets[&Sym] = Offset;
}

void TMS340COFFObjectWriter::setOptionalImport(const MCSymbol &Sym) {
  OptionalImports.insert(&Sym);
}

void TMS340COFFObjectWriter::setCacheAlignment(const MCSection &Sec) {
  CacheAlignedSections.insert(&Sec);
}

void llvm::setTMS340COFFCacheAlignment(MCObjectWriter &Writer,
                                       const MCSection &Sec) {
  static_cast<TMS340COFFObjectWriter &>(Writer).setCacheAlignment(Sec);
}

void llvm::setTMS340COFFOptionalImport(MCObjectWriter &Writer,
                                       const MCSymbol &Sym) {
  static_cast<TMS340COFFObjectWriter &>(Writer).setOptionalImport(Sym);
}

void llvm::setTMS340COFFSymbolBitOffset(MCObjectWriter &Writer,
                                        const MCSymbol &Sym, int8_t Offset) {
  static_cast<TMS340COFFObjectWriter &>(Writer).setSymbolBitOffset(Sym, Offset);
}

void TMS340COFFObjectWriter::appendDebugRecords(
    ArrayRef<TMS340::COFFDebugRecord> Records) {
  const size_t First = DebugRecords.size();
  DebugRecords.append(Records.begin(), Records.end());
  for (auto &Record : MutableArrayRef(DebugRecords).drop_front(First))
    Record.Related += First;
}

void llvm::TMS340::appendCOFFDebugRecords(MCObjectWriter &Writer,
                                          ArrayRef<COFFDebugRecord> Records) {
  static_cast<TMS340COFFObjectWriter &>(Writer).appendDebugRecords(Records);
}

std::unique_ptr<MCObjectWriter>
llvm::createTMS340COFFObjectWriter(raw_pwrite_stream &OS, bool IsTMS34020) {
  return std::make_unique<TMS340COFFObjectWriter>(OS, IsTMS34020);
}

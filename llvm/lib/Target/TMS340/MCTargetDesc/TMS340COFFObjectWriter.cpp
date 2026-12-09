//===-- TMS340COFFObjectWriter.cpp - TI COFF writer -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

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
#include <algorithm>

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

  struct Section {
    const MCSection *MC;
    uint32_t Size;
    uint32_t FileOffset;
    uint16_t Flags;
    uint32_t RelocationOffset = 0;
  };

  struct Symbol {
    StringRef Name;
    uint32_t StringOffset;
    uint32_t Value;
    int16_t SectionNumber;
    uint8_t Storage;
    const MCSymbol *MC = nullptr;
  };

  raw_pwrite_stream &OS;
  support::endian::Writer W;
  const uint16_t FileFlags;
  DenseMap<const MCSymbol *, int8_t> SymbolBitOffsets;
  DenseSet<const MCSymbol *> OptionalImports;
  DenseSet<const MCSection *> CacheAlignedSections;

  DenseMap<const MCSection *, SmallVector<Relocation, 4>> Relocations;

  bool collectSymbols(ArrayRef<Section> Sections,
                      SmallVectorImpl<Symbol> &Symbols,
                      SmallString<128> &Strings) const;
  bool bindRelocations(MutableArrayRef<Section> Sections,
                       ArrayRef<Symbol> Symbols, uint64_t &Offset);
  void writeSectionHeader(const Section &Sec);
  void writeRelocations(ArrayRef<Section> Sections);
  void writeSymbol(const Symbol &Sym, bool HasAux);
  void writeSymbols(ArrayRef<Section> Sections, ArrayRef<Symbol> Symbols,
                    StringRef Strings);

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
  SmallString<128> Strings;
  if (!collectSymbols(Sections, Symbols, Strings) ||
      !bindRelocations(Sections, Symbols, Offset))
    return 0;

  const uint64_t NumSymbols =
      2 * (Sections.size() + FileNames.size()) + Symbols.size();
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
  writeSymbols(Sections, Symbols, Strings);
  return OS.tell() - Start;
}

bool TMS340COFFObjectWriter::collectSymbols(ArrayRef<Section> Sections,
                                            SmallVectorImpl<Symbol> &Symbols,
                                            SmallString<128> &Strings) const {
  DenseMap<const MCSection *, int16_t> SectionNumbers;
  for (auto [Index, Sec] : llvm::enumerate(Sections))
    SectionNumbers[Sec.MC] = Index + 1;
  for (const MCSymbol &Base : Asm->symbols()) {
    const auto &Sym = static_cast<const MCSymbolELF &>(Base);
    // The COFF section records already describe these symbols.
    if (Sym.isTemporary() || Sym.getType() == ELF::STT_SECTION ||
        OptionalImports.contains(&Sym))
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

    StringRef Name = Sym.getName();
    uint32_t StringOffset = 0;
    if (Name.size() > 8) {
      if (Strings.size() + Name.size() + 5 > UINT32_MAX) {
        Asm->reportError(SMLoc(), "TI COFF string table exceeds 32 bits");
        return false;
      }
      StringOffset = 4 + Strings.size();
      Strings.append(Name);
      Strings.push_back(0);
    }
    uint8_t Storage = Binding == ELF::STB_GLOBAL || Sym.isUndefined()
                          ? ExternalSymbol
                          : StaticSymbol;
    Symbols.push_back({Name, StringOffset, static_cast<uint32_t>(Value), Number,
                       Storage, &Sym});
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
  W.write<uint16_t>(0); // No type information for an assembly symbol.
  W.write<uint8_t>(Sym.Storage);
  W.write<uint8_t>(HasAux);
}

void TMS340COFFObjectWriter::writeSymbols(ArrayRef<Section> Sections,
                                          ArrayRef<Symbol> Symbols,
                                          StringRef Strings) {
  for (auto [Index, Entry] : llvm::enumerate(FileNames)) {
    // A.7.5 links the file symbols into a circular list.
    uint32_t Next = Index + 1 == FileNames.size() ? 0 : (Index + 1) * 2;
    writeSymbol({".file", 0, Next, -2, FileSymbol}, true);
    StringRef Name = StringRef(Entry.first).take_front(14);
    OS << Name;
    OS.write_zeros(SymbolSize - Name.size());
  }
  for (auto [Index, Sec] : llvm::enumerate(Sections)) {
    writeSymbol({Sec.MC->getName(), 0, 0, static_cast<int16_t>(Index + 1),
                 StaticSymbol},
                true);
    W.write<uint32_t>(Sec.Size * 8);
    W.write<uint16_t>(Relocations[Sec.MC].size());
    OS.write_zeros(SymbolSize - 6);
  }
  for (const Symbol &Sym : Symbols)
    writeSymbol(Sym, false);
  if (!Strings.empty()) {
    W.write<uint32_t>(4 + Strings.size());
    OS << Strings;
  }
}

bool TMS340COFFObjectWriter::bindRelocations(MutableArrayRef<Section> Sections,
                                             ArrayRef<Symbol> Symbols,
                                             uint64_t &Offset) {
  if (Relocations.empty())
    return true;
  DenseMap<const MCSection *, uint32_t> SectionIndices;
  uint32_t Next = 2 * FileNames.size();
  for (const Section &Sec : Sections) {
    SectionIndices[Sec.MC] = Next;
    Next += 2;
  }
  DenseMap<const MCSymbol *, uint32_t> SymbolIndices;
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
  W.write<uint32_t>(0); // Line-number table pointer.
  W.write<uint16_t>(Relocations[Sec.MC].size());
  W.write<uint16_t>(0); // Line count.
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

std::unique_ptr<MCObjectWriter>
llvm::createTMS340COFFObjectWriter(raw_pwrite_stream &OS, bool IsTMS34020) {
  return std::make_unique<TMS340COFFObjectWriter>(OS, IsTMS34020);
}

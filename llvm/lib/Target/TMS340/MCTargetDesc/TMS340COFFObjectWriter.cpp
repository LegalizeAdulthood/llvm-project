//===-- TMS340COFFObjectWriter.cpp - TI COFF writer -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/MC/MCAssembler.h"
#include "llvm/MC/MCObjectWriter.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/MCValue.h"
#include "llvm/Support/EndianStream.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

namespace {
constexpr uint16_t FileMagic = 0x0090;
constexpr uint16_t NoLineNumbers = 0x0004;
constexpr uint16_t LittleEndianWords = 0x0040;
constexpr uint16_t TextSection = 0x0020;
constexpr uint16_t DataSection = 0x0040;
constexpr uint16_t BSSSection = 0x0080;
constexpr uint32_t FileHeaderSize = 20;
constexpr uint32_t SectionHeaderSize = 40;

class TMS340COFFObjectWriter final : public MCObjectWriter {
  struct Section {
    const MCSection *MC;
    uint32_t Size;
    uint32_t FileOffset;
    uint16_t Flags;
  };

  raw_pwrite_stream &OS;
  support::endian::Writer W;

  void writeSectionHeader(const Section &Sec);

public:
  explicit TMS340COFFObjectWriter(raw_pwrite_stream &OS)
      : OS(OS), W(OS, llvm::endianness::little) {}

  void recordRelocation(const MCFragment &F, const MCFixup &Fixup,
                        MCValue Target, uint64_t &FixedValue) override;
  uint64_t writeObject() override;
};
} // namespace

void TMS340COFFObjectWriter::recordRelocation(const MCFragment &,
                                            const MCFixup &Fixup, MCValue,
                                            uint64_t &) {
  Asm->reportError(Fixup.getLoc(), "TI COFF relocation is unsupported");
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
    const uint16_t Flags = IsBSS          ? BSSSection
                           : Sec.isText() ? TextSection
                                          : DataSection;
    Sections.push_back(
        {&Sec, static_cast<uint32_t>(alignTo(Size, 2)), 0, Flags});
  }
  if (Sections.size() > UINT16_MAX) {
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
    if (!Sec.Size || Sec.Flags == BSSSection)
      continue;
    Sec.FileOffset = Offset;
    Offset += Sec.Size;
    if (Offset > UINT32_MAX) {
      Asm->reportError(SMLoc(), "TI COFF file offset exceeds 32 bits");
      return 0;
    }
  }
  uint64_t Start = OS.tell();

  // TI TMS34010 Assembly Language Tools User's Guide, Appendix A.
  W.write<uint16_t>(FileMagic);
  W.write<uint16_t>(Sections.size());
  OS.write_zeros(12); // Timestamp, symbol table pointer, and symbol count.
  W.write<uint16_t>(0); // Relocatable objects omit the optional header.
  W.write<uint16_t>(NoLineNumbers | LittleEndianWords);

  for (const Section &Sec : Sections)
    writeSectionHeader(Sec);
  for (const Section &Sec : Sections) {
    if (!Sec.FileOffset)
      continue;
    Asm->writeSectionData(OS, Sec.MC);
    OS.write_zeros(Sec.Size - Asm->getSectionFileSize(*Sec.MC));
  }
  return OS.tell() - Start;
}

void TMS340COFFObjectWriter::writeSectionHeader(const Section &Sec) {
  StringRef Name = Sec.MC->getName();
  OS << Name;
  OS.write_zeros(8 - Name.size());
  OS.write_zeros(8); // Physical and virtual addresses.
  W.write<uint32_t>(Sec.Size * 8);
  W.write<uint32_t>(Sec.FileOffset);
  OS.write_zeros(12); // Relocation and line-number pointers and counts.
  W.write<uint16_t>(Sec.Flags);
  OS.write_zeros(2); // Reserved byte and memory page.
}

std::unique_ptr<MCObjectWriter>
llvm::createTMS340COFFObjectWriter(raw_pwrite_stream &OS) {
  return std::make_unique<TMS340COFFObjectWriter>(OS);
}

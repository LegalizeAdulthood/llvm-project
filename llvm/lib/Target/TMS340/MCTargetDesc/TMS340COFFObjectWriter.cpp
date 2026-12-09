//===-- TMS340COFFObjectWriter.cpp - TI COFF writer -----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "llvm/MC/MCAssembler.h"
#include "llvm/MC/MCObjectWriter.h"
#include "llvm/MC/MCSection.h"
#include "llvm/MC/MCValue.h"
#include "llvm/Support/EndianStream.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

namespace {
constexpr uint16_t FileMagic = 0x0090;
constexpr uint16_t NoLineNumbers = 0x0004;
constexpr uint16_t LittleEndianWords = 0x0040;
constexpr uint16_t TextSection = 0x0020;
constexpr uint32_t FileHeaderSize = 20;
constexpr uint32_t SectionHeaderSize = 40;

class TMS340COFFObjectWriter final : public MCObjectWriter {
  raw_pwrite_stream &OS;

public:
  explicit TMS340COFFObjectWriter(raw_pwrite_stream &OS) : OS(OS) {}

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
  const MCSection *Text = nullptr;
  for (const MCSection &Section : *Asm) {
    if (Section.getName() != ".text" || Text) {
      Asm->reportError(SMLoc(), "TI COFF currently supports one .text section");
      return 0;
    }
    Text = &Section;
  }
  uint64_t Size = Text ? Asm->getSectionFileSize(*Text) : 0;
  if (Size > UINT32_MAX / 8 - 1) {
    Asm->reportError(SMLoc(), "TI COFF section size exceeds 32 bits");
    return 0;
  }
  uint32_t PaddedSize = alignTo(Size, 2);
  uint64_t Start = OS.tell();
  support::endian::Writer W(OS, llvm::endianness::little);

  // TI TMS34010 Assembly Language Tools User's Guide, Appendix A.
  W.write<uint16_t>(FileMagic);
  W.write<uint16_t>(Text ? 1 : 0);
  OS.write_zeros(12); // Timestamp, symbol table pointer, and symbol count.
  W.write<uint16_t>(0); // Relocatable objects omit the optional header.
  W.write<uint16_t>(NoLineNumbers | LittleEndianWords);

  if (Text) {
    OS.write(".text", 5);
    OS.write_zeros(3);
    OS.write_zeros(8); // Physical and virtual addresses.
    W.write<uint32_t>(PaddedSize * 8);
    W.write<uint32_t>(Size ? FileHeaderSize + SectionHeaderSize : 0);
    OS.write_zeros(12); // Relocation and line-number pointers and counts.
    W.write<uint16_t>(TextSection);
    OS.write_zeros(2); // Reserved byte and memory page.
    Asm->writeSectionData(OS, Text);
    OS.write_zeros(PaddedSize - Size);
  }
  return OS.tell() - Start;
}

std::unique_ptr<MCObjectWriter>
llvm::createTMS340COFFObjectWriter(raw_pwrite_stream &OS) {
  return std::make_unique<TMS340COFFObjectWriter>(OS);
}

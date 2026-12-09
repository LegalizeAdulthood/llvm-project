//===-- TMS340Disassembler.cpp - Disassembler------------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/ADT/APInt.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCDecoder.h"
#include "llvm/MC/MCDecoderOps.h"
#include "llvm/MC/MCDisassembler/MCDisassembler.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Endian.h"
#include "llvm/Support/MathExtras.h"
#include <algorithm>

#define DEBUG_TYPE "tms340-disassembler"

using namespace llvm;
using namespace llvm::MCD;
using DecodeStatus = MCDisassembler::DecodeStatus;

namespace {
class TMS340Disassembler : public MCDisassembler {
public:
  using MCDisassembler::MCDisassembler;

  DecodeStatus getInstruction(MCInst &Inst, uint64_t &Size,
                              ArrayRef<uint8_t> Bytes, uint64_t Address,
                              raw_ostream &Comments) const override;
};
} // namespace

static DecodeStatus DecodeGR32RegisterClass(MCInst &Inst, uint64_t Encoding,
                                            uint64_t Address,
                                            const MCDisassembler *Decoder) {
  const MCRegisterInfo &MRI = *Decoder->getContext().getRegisterInfo();
  const MCRegisterClass &Regs = MRI.getRegClass(TMS340::GR32RegClassID);
  if (Encoding >= Regs.getNumRegs())
    return MCDisassembler::Fail;
  Inst.addOperand(MCOperand::createReg(Regs.getRegister(Encoding)));
  return MCDisassembler::Success;
}

template <unsigned Limit = 32>
static DecodeStatus decodeCompactImmediate(MCInst &Inst, uint64_t Encoding,
                                           uint64_t Address,
                                           const MCDisassembler *Decoder) {
  // Zero in the encoded field represents the largest count.
  Inst.addOperand(MCOperand::createImm(Encoding == 0 ? Limit : Encoding));
  return MCDisassembler::Success;
}

static DecodeStatus decodeComplementedBitIndex(MCInst &Inst, uint64_t Encoding,
                                               uint64_t,
                                               const MCDisassembler *) {
  Inst.addOperand(MCOperand::createImm(~Encoding & 0x1f));
  return MCDisassembler::Success;
}

static DecodeStatus decodeNegatedShiftCount(MCInst &Inst, uint64_t Encoding,
                                            uint64_t, const MCDisassembler *) {
  Inst.addOperand(MCOperand::createImm(-Encoding & 0x1f));
  return MCDisassembler::Success;
}

template <unsigned Width, bool Complemented = false>
static DecodeStatus decodeSignedImmediate(MCInst &Inst, uint64_t Encoding,
                                          uint64_t Address,
                                          const MCDisassembler *Decoder) {
  if constexpr (Complemented)
    Encoding = ~Encoding;
  Inst.addOperand(MCOperand::createImm(SignExtend64<Width>(Encoding)));
  return MCDisassembler::Success;
}

template <typename InsnType>
static DecodeStatus decodeMoveRegisters(MCInst &Inst, const InsnType &Insn,
                                        uint64_t Address,
                                        const MCDisassembler *Decoder) {
  const unsigned Word = fieldFromInstruction(Insn, 0, 16);
  const unsigned SrcBank = Word & 0x10;
  const unsigned DstBank = SrcBank ^ ((Word >> 5) & 0x10);
  const unsigned Dst = DstBank | (Word & 0xf);
  const unsigned Src = SrcBank | ((Word >> 5) & 0xf);
  if (DecodeGR32RegisterClass(Inst, Dst, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  return DecodeGR32RegisterClass(Inst, Src, Address, Decoder);
}

template <bool HasTiedDestination, typename InsnType>
static DecodeStatus decodeSameFileRegisters(MCInst &Inst, const InsnType &Insn,
                                            uint64_t Address,
                                            const MCDisassembler *Decoder) {
  const unsigned Word = fieldFromInstruction(Insn, 0, 16);
  const unsigned Dst = Word & 0x1f;
  const unsigned Src = (Word & 0x10) | ((Word >> 5) & 0xf);
  if (DecodeGR32RegisterClass(Inst, Dst, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  if constexpr (HasTiedDestination)
    Inst.addOperand(Inst.getOperand(0));
  return DecodeGR32RegisterClass(Inst, Src, Address, Decoder);
}

template <bool UpdatesDst = false, typename InsnType>
static DecodeStatus decodeSameFileWithOffset(MCInst &Inst, const InsnType &Insn,
                                             uint64_t Address,
                                             const MCDisassembler *Decoder) {
  if (decodeSameFileRegisters<UpdatesDst>(Inst, Insn, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  return decodeSignedImmediate<16>(Inst, fieldFromInstruction(Insn, 16, 16),
                                   Address, Decoder);
}

template <typename InsnType>
static DecodeStatus
decodeSameFileWithTwoOffsets(MCInst &Inst, const InsnType &Insn,
                             uint64_t Address, const MCDisassembler *Decoder) {
  if (decodeSameFileWithOffset(Inst, Insn, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  return decodeSignedImmediate<16>(Inst, fieldFromInstruction(Insn, 32, 16),
                                   Address, Decoder);
}

template <typename InsnType>
static DecodeStatus decodeMoveFieldSelector(MCInst &Inst,
                                            const InsnType &Insn) {
  Inst.addOperand(MCOperand::createImm(fieldFromInstruction(Insn, 9, 1)));
  return MCDisassembler::Success;
}

template <bool UpdatesDst = false, typename InsnType>
static DecodeStatus
decodeSameFileWithFieldOffset(MCInst &Inst, const InsnType &Insn,
                              uint64_t Address, const MCDisassembler *Decoder) {
  if (decodeSameFileWithOffset<UpdatesDst>(Inst, Insn, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  return decodeMoveFieldSelector(Inst, Insn);
}

template <typename InsnType>
static DecodeStatus
decodeSameFileWithTwoFieldOffsets(MCInst &Inst, const InsnType &Insn,
                                  uint64_t Address,
                                  const MCDisassembler *Decoder) {
  if (decodeSameFileWithTwoOffsets(Inst, Insn, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  return decodeMoveFieldSelector(Inst, Insn);
}

template <bool UpdatesDst = false, bool UpdatesSrc = false, typename InsnType>
static DecodeStatus decodeSameFileWithField(MCInst &Inst, const InsnType &Insn,
                                            uint64_t Address,
                                            const MCDisassembler *Decoder) {
  if (decodeSameFileRegisters<false>(Inst, Insn, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  if constexpr (UpdatesDst)
    Inst.addOperand(Inst.getOperand(0));
  if constexpr (UpdatesSrc)
    Inst.addOperand(Inst.getOperand(1));
  return decodeMoveFieldSelector(Inst, Insn);
}

static DecodeStatus decodeShortLoopTarget(MCInst &Inst, uint64_t Encoding,
                                          uint64_t Address,
                                          const MCDisassembler *Decoder) {
  const int64_t Magnitude = Encoding & 0x1f;
  const int64_t Words = Encoding == 0x20  ? TMS340::DSJSBackwardZero
                        : Encoding & 0x20 ? -Magnitude
                                          : Magnitude;
  Inst.addOperand(MCOperand::createImm(Words));
  return MCDisassembler::Success;
}

#include "TMS340GenDisassemblerTables.inc"

static unsigned getInstructionSize(uint16_t Word, const MCSubtargetInfo &STI) {
  if (STI.hasFeature(TMS340::FeatureTMS34020)) {
    // Long coprocessor commands and transfers
    if (Word == 0x0600 || (Word & 0xffe0) == 0x0620 ||
        (Word & 0xffc0) == 0x0640 || (Word & 0xffc0) == 0x0680 ||
        (Word & 0xffc0) == 0x06c0 || (Word & 0xffe0) == 0x0820)
      return 6;
    if ((Word & 0xff80) == 0xd800) // CEXECS
      return 4;
    if (Word == 0x080f) // TRAPL
      return 4;
    if ((Word & 0xffe0) == 0x0c00) // ADDXYI
      return 6;
  }
  if (Word == 0x0340 || (Word & 0xfdff) == 0x05c0) // MOVBaa, MOVEaa
    return 10;
  if ((Word & 0xf0ff) == 0xc080 || Word == 0x0d5f) // JAcc, CALLA
    return 6;
  if ((Word & 0xf0ff) == 0xc000 || Word == 0x0d3f) // Long JRcc, CALLR
    return 4;

  switch (Word & 0xfc00) {
  case 0xac00: // MOVBrmo and MOVBmor
  case 0xb000: // MOVErmo
  case 0xb400: // MOVEmor
  case 0xd000: // MOVEmomp
    return 4;
  case 0xb800: // MOVEmomo
    return 6;
  }
  if ((Word & 0xfe00) == 0xbc00) // MOVBmomo
    return 6;
  const uint16_t AbsoluteOpcode = Word & 0xfde0;
  switch (AbsoluteOpcode) {
  case 0x0580: // MOVEra
  case 0x05a0: // MOVEar
  case 0xd400: // MOVEamp
    return 6;
  }

  switch (Word & 0xffe0) {
  case 0x0980: // MMTM
  case 0x09a0: // MMFM
  case 0x09c0: // MOVIW
  case 0x0b00: // ADDIW
  case 0x0b40: // CMPIW
  case 0x0be0: // SUBIW
  case 0x0d80: // DSJ
  case 0x0da0: // DSJEQ
  case 0x0dc0: // DSJNE
    return 4;
  case 0x05e0: // MOVBra
  case 0x07e0: // MOVBar
  case 0x09e0: // MOVIL
  case 0x0b20: // ADDIL
  case 0x0b60: // CMPIL
  case 0x0b80: // ANDI
  case 0x0ba0: // ORI
  case 0x0bc0: // XORI
  case 0x0d00: // SUBIL
    return 6;
  default:
    return 2;
  }
}

DecodeStatus TMS340Disassembler::getInstruction(MCInst &Inst, uint64_t &Size,
                                                ArrayRef<uint8_t> Bytes,
                                                uint64_t Address,
                                                raw_ostream &Comments) const {
  Size = 0;
  if (Bytes.size() < 2)
    return Fail;

  const uint16_t Word = support::endian::read16le(Bytes.data());
  const unsigned InstructionSize = getInstructionSize(Word, STI);
  Size = std::min<size_t>(Bytes.size(), InstructionSize);
  if (Size < InstructionSize)
    return Fail;

  switch (InstructionSize) {
  case 2:
    return decodeInstruction(DecoderTable16, Inst, Word, Address, this, STI);
  case 4:
    return decodeInstruction(DecoderTable32, Inst,
                             support::endian::read32le(Bytes.data()), Address,
                             this, STI);
  case 6: {
    const uint64_t Imm = support::endian::read32le(Bytes.data() + 2);
    return decodeInstruction(DecoderTable48, Inst, Word | (Imm << 16), Address,
                             this, STI);
  }
  case 10: {
    APInt Encoding(80, Word);
    Encoding.insertBits(support::endian::read32le(Bytes.data() + 2), 16, 32);
    Encoding.insertBits(support::endian::read32le(Bytes.data() + 6), 48, 32);
    return decodeInstruction(DecoderTable80, Inst, Encoding, Address, this,
                             STI);
  }
  }
  llvm_unreachable("unexpected TMS340 instruction size");
}

static MCDisassembler *createTMS340Disassembler(const Target &,
                                                const MCSubtargetInfo &STI,
                                                MCContext &Ctx) {
  return new TMS340Disassembler(STI, Ctx);
}

extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340Disassembler() {
  TargetRegistry::RegisterMCDisassembler(getTheTMS340Target(),
                                         createTMS340Disassembler);
}

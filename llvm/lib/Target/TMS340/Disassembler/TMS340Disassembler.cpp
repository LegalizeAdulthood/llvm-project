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
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCDecoder.h"
#include "llvm/MC/MCDecoderOps.h"
#include "llvm/MC/MCDisassembler/MCDisassembler.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/Endian.h"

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

static DecodeStatus decodeMOVKImmediate(MCInst &Inst, uint64_t Encoding,
                                        uint64_t Address,
                                        const MCDisassembler *Decoder) {
  // Zero in the five-bit field encodes the constant 32.
  Inst.addOperand(MCOperand::createImm(Encoding == 0 ? 32 : Encoding));
  return MCDisassembler::Success;
}

static DecodeStatus decodeMoveRegisters(MCInst &Inst, uint64_t Word,
                                        uint64_t Address,
                                        const MCDisassembler *Decoder) {
  const unsigned SrcBank = Word & 0x10;
  const unsigned DstBank = SrcBank ^ ((Word >> 5) & 0x10);
  const unsigned Dst = DstBank | (Word & 0xf);
  const unsigned Src = SrcBank | ((Word >> 5) & 0xf);
  if (DecodeGR32RegisterClass(Inst, Dst, Address, Decoder) ==
      MCDisassembler::Fail)
    return MCDisassembler::Fail;
  return DecodeGR32RegisterClass(Inst, Src, Address, Decoder);
}

#include "TMS340GenDisassemblerTables.inc"

DecodeStatus TMS340Disassembler::getInstruction(MCInst &Inst, uint64_t &Size,
                                                ArrayRef<uint8_t> Bytes,
                                                uint64_t Address,
                                                raw_ostream &Comments) const {
  Size = 0;
  if (Bytes.size() < 2)
    return Fail;

  Size = 2;
  const uint16_t Word = support::endian::read16le(Bytes.data());
  return decodeInstruction(DecoderTable16, Inst, Word, Address, this, STI);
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

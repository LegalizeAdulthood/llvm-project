//===-- TMS340MCTargetDesc.cpp - MC components-----------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCCodeEmitter.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCFixup.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstPrinter.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/EndianStream.h"

#define GET_INSTRINFO_MC_DESC
#include "TMS340GenInstrInfo.inc"

#define GET_REGINFO_MC_DESC
#include "TMS340GenRegisterInfo.inc"

#define GET_SUBTARGETINFO_MC_DESC
#include "TMS340GenSubtargetInfo.inc"

using namespace llvm;

namespace {
class TMS340MCAsmInfo : public MCAsmInfo {
public:
  TMS340MCAsmInfo(const Triple &, const MCTargetOptions &);
};

class TMS340InstPrinter : public MCInstPrinter {
public:
  using MCInstPrinter::MCInstPrinter;

  void printInst(const MCInst *MI, uint64_t Address, StringRef Annot,
                 const MCSubtargetInfo &STI, raw_ostream &OS) override;
  std::pair<const char *, uint64_t>
  getMnemonic(const MCInst &MI) const override;
  void printInstruction(const MCInst *MI, uint64_t Address, raw_ostream &OS);
  static const char *getRegisterName(MCRegister Reg);

private:
  void printOperand(const MCInst *MI, unsigned OpNo, raw_ostream &OS);
};

class TMS340MCCodeEmitter : public MCCodeEmitter {
  const MCRegisterInfo &MRI;

public:
  explicit TMS340MCCodeEmitter(const MCRegisterInfo &MRI) : MRI(MRI) {}

  void encodeInstruction(const MCInst &MI, SmallVectorImpl<char> &Bytes,
                         SmallVectorImpl<MCFixup> &Fixups,
                         const MCSubtargetInfo &STI) const override;

private:
  uint64_t getBinaryCodeForInstr(const MCInst &MI,
                                 SmallVectorImpl<MCFixup> &Fixups,
                                 const MCSubtargetInfo &STI) const;
  unsigned getMachineOpValue(const MCInst &MI, const MCOperand &Op,
                             SmallVectorImpl<MCFixup> &Fixups,
                             const MCSubtargetInfo &STI) const;
};
} // namespace

TMS340MCAsmInfo::TMS340MCAsmInfo(const Triple &, const MCTargetOptions &Options)
    : MCAsmInfo(Options) {
  CodePointerSize = 4;
  CalleeSaveStackSlotSize = 4;
  MinInstAlignment = 2;
  CommentString = ";";
}

void TMS340InstPrinter::printInst(const MCInst *MI, uint64_t Address,
                                  StringRef Annot, const MCSubtargetInfo &STI,
                                  raw_ostream &OS) {
  printInstruction(MI, Address, OS);
  printAnnotation(OS, Annot);
}

void TMS340InstPrinter::printOperand(const MCInst *MI, unsigned OpNo,
                                     raw_ostream &OS) {
  const MCOperand &Op = MI->getOperand(OpNo);
  if (Op.isReg())
    OS << getRegisterName(Op.getReg());
  else
    OS << Op.getImm();
}

void TMS340MCCodeEmitter::encodeInstruction(const MCInst &MI,
                                            SmallVectorImpl<char> &Bytes,
                                            SmallVectorImpl<MCFixup> &Fixups,
                                            const MCSubtargetInfo &STI) const {
  const auto Word =
      static_cast<uint16_t>(getBinaryCodeForInstr(MI, Fixups, STI));
  support::endian::write(Bytes, Word, llvm::endianness::little);
}

unsigned TMS340MCCodeEmitter::getMachineOpValue(const MCInst &,
                                                const MCOperand &Op,
                                                SmallVectorImpl<MCFixup> &,
                                                const MCSubtargetInfo &) const {
  return Op.isReg() ? MRI.getEncodingValue(Op.getReg()) : Op.getImm();
}

#include "TMS340GenAsmWriter.inc"
#include "TMS340GenMCCodeEmitter.inc"

static MCInstrInfo *createTMS340MCInstrInfo() {
  auto *Info = new MCInstrInfo();
  InitTMS340MCInstrInfo(Info);
  return Info;
}

static MCRegisterInfo *createTMS340MCRegisterInfo(const Triple &) {
  auto *Info = new MCRegisterInfo();
  InitTMS340MCRegisterInfo(Info, 0);
  return Info;
}

static MCSubtargetInfo *createTMS340MCSubtargetInfo(const Triple &TT,
                                                    StringRef CPU,
                                                    StringRef Features) {
  if (CPU.empty())
    CPU = "tms34010";
  return createTMS340MCSubtargetInfoImpl(TT, CPU, CPU, Features);
}

static MCInstPrinter *createTMS340InstPrinter(const Triple &, unsigned Variant,
                                              const MCAsmInfo &MAI,
                                              const MCInstrInfo &MII,
                                              const MCRegisterInfo &MRI) {
  if (Variant != 0)
    return nullptr;
  return new TMS340InstPrinter(MAI, MII, MRI);
}

static MCCodeEmitter *createTMS340MCCodeEmitter(const MCInstrInfo &,
                                                MCContext &Ctx) {
  return new TMS340MCCodeEmitter(*Ctx.getRegisterInfo());
}

extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340TargetMC() {
  Target &T = getTheTMS340Target();
  RegisterMCAsmInfo<TMS340MCAsmInfo> AsmInfo(T);
  TargetRegistry::RegisterMCInstrInfo(T, createTMS340MCInstrInfo);
  TargetRegistry::RegisterMCRegInfo(T, createTMS340MCRegisterInfo);
  TargetRegistry::RegisterMCSubtargetInfo(T, createTMS340MCSubtargetInfo);
  TargetRegistry::RegisterMCInstPrinter(T, createTMS340InstPrinter);
  TargetRegistry::RegisterMCCodeEmitter(T, createTMS340MCCodeEmitter);
}

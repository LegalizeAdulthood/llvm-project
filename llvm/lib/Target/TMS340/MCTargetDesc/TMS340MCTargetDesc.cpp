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
#include "llvm/ADT/APInt.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/MC/MCAsmBackend.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCCodeEmitter.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCELFObjectWriter.h"
#include "llvm/MC/MCFixup.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstPrinter.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/EndianStream.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"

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
  void printLongImmRegister(const MCInst *MI, unsigned OpNo, raw_ostream &OS);
};

class TMS340MCCodeEmitter : public MCCodeEmitter {
  const MCInstrInfo &MII;
  const MCRegisterInfo &MRI;

public:
  TMS340MCCodeEmitter(const MCInstrInfo &MII, const MCRegisterInfo &MRI);

  void encodeInstruction(const MCInst &MI, SmallVectorImpl<char> &Bytes,
                         SmallVectorImpl<MCFixup> &Fixups,
                         const MCSubtargetInfo &STI) const override;

private:
  void getBinaryCodeForInstr(const MCInst &MI, SmallVectorImpl<MCFixup> &Fixups,
                             APInt &Inst, APInt &Scratch,
                             const MCSubtargetInfo &STI) const;
  void encodeMoveDst(const MCInst &MI, unsigned OpNo, APInt &Value,
                     SmallVectorImpl<MCFixup> &Fixups,
                     const MCSubtargetInfo &STI) const;
  void encodeComplementedImmediate(const MCInst &MI, unsigned OpNo,
                                   APInt &Value,
                                   SmallVectorImpl<MCFixup> &Fixups,
                                   const MCSubtargetInfo &STI) const;
  void encodeNegatedShiftCount(const MCInst &MI, unsigned OpNo, APInt &Value,
                               SmallVectorImpl<MCFixup> &Fixups,
                               const MCSubtargetInfo &STI) const;
  void getMachineOpValue(const MCInst &MI, const MCOperand &Op, APInt &Value,
                         SmallVectorImpl<MCFixup> &Fixups,
                         const MCSubtargetInfo &STI) const;
};

class TMS340ELFObjectWriter : public MCELFObjectTargetWriter {
public:
  TMS340ELFObjectWriter();

  unsigned getRelocType(const MCFixup &, const MCValue &, bool) const override;
};

class TMS340AsmBackend : public MCAsmBackend {
public:
  TMS340AsmBackend() : MCAsmBackend(llvm::endianness::little) {}

  std::unique_ptr<MCObjectTargetWriter>
  createObjectTargetWriter() const override;
  void applyFixup(const MCFragment &, const MCFixup &Fixup, const MCValue &,
                  uint8_t *, uint64_t, bool) override;
  bool writeNopData(raw_ostream &, uint64_t Count,
                    const MCSubtargetInfo *) const override {
    return Count == 0;
  }
};
} // namespace

TMS340MCAsmInfo::TMS340MCAsmInfo(const Triple &, const MCTargetOptions &Options)
    : MCAsmInfo(Options) {
  CodePointerSize = 4;
  CalleeSaveStackSlotSize = 4;
  MinInstAlignment = 2;
  MaxInstLength = 10;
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

void TMS340InstPrinter::printLongImmRegister(const MCInst *MI, unsigned OpNo,
                                             raw_ostream &OS) {
  printOperand(MI, OpNo, OS);
  // A small immediate needs L to retain its long encoding on reassembly.
  if (isInt<16>(MI->getOperand(MI->getNumOperands() - 1).getImm()))
    OS << ", L";
}

TMS340MCCodeEmitter::TMS340MCCodeEmitter(const MCInstrInfo &MII,
                                         const MCRegisterInfo &MRI)
    : MII(MII), MRI(MRI) {}

void TMS340MCCodeEmitter::encodeInstruction(const MCInst &MI,
                                            SmallVectorImpl<char> &Bytes,
                                            SmallVectorImpl<MCFixup> &Fixups,
                                            const MCSubtargetInfo &STI) const {
  APInt Encoding, Scratch;
  getBinaryCodeForInstr(MI, Fixups, Encoding, Scratch, STI);
  const unsigned Size = MII.get(MI.getOpcode()).getSize();
  for (unsigned I = 0; I < Size; I += 2)
    support::endian::write(
        Bytes,
        static_cast<uint16_t>(Encoding.extractBitsAsZExtValue(16, I * 8)),
        llvm::endianness::little);
}

void TMS340MCCodeEmitter::encodeMoveDst(const MCInst &MI, unsigned OpNo,
                                        APInt &Value,
                                        SmallVectorImpl<MCFixup> &,
                                        const MCSubtargetInfo &) const {
  const unsigned Dst = MRI.getEncodingValue(MI.getOperand(OpNo).getReg());
  const unsigned Src = MRI.getEncodingValue(MI.getOperand(1).getReg());
  // Use bit 4 of the encoded operand for M instead of the destination file.
  Value = (Dst & 0xf) | ((Dst ^ Src) & 0x10);
}

void TMS340MCCodeEmitter::encodeComplementedImmediate(
    const MCInst &MI, unsigned OpNo, APInt &Value, SmallVectorImpl<MCFixup> &,
    const MCSubtargetInfo &) const {
  Value = ~static_cast<uint32_t>(MI.getOperand(OpNo).getImm());
}

void TMS340MCCodeEmitter::encodeNegatedShiftCount(
    const MCInst &MI, unsigned OpNo, APInt &Value, SmallVectorImpl<MCFixup> &,
    const MCSubtargetInfo &) const {
  Value = -static_cast<unsigned>(MI.getOperand(OpNo).getImm()) & 0x1f;
}

void TMS340MCCodeEmitter::getMachineOpValue(const MCInst &, const MCOperand &Op,
                                            APInt &Value,
                                            SmallVectorImpl<MCFixup> &,
                                            const MCSubtargetInfo &) const {
  Value = Op.isReg() ? MRI.getEncodingValue(Op.getReg())
                     : static_cast<uint64_t>(Op.getImm());
}

TMS340ELFObjectWriter::TMS340ELFObjectWriter()
    : MCELFObjectTargetWriter(/*Is64Bit=*/false, ELF::ELFOSABI_NONE,
                              // No assigned ELF machine number.
                              ELF::EM_NONE, /*HasRelocationAddend=*/false) {}

unsigned TMS340ELFObjectWriter::getRelocType(const MCFixup &, const MCValue &,
                                             bool) const {
  llvm_unreachable(
      "TMS340AsmBackend rejects fixups without recording relocations");
}

std::unique_ptr<MCObjectTargetWriter>
TMS340AsmBackend::createObjectTargetWriter() const {
  return std::make_unique<TMS340ELFObjectWriter>();
}

void TMS340AsmBackend::applyFixup(const MCFragment &, const MCFixup &Fixup,
                                  const MCValue &, uint8_t *, uint64_t, bool) {
  getContext().reportError(Fixup.getLoc(), "TMS340 fixups are not supported");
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
  if (CPU != "tms34010" && CPU != "tms34020" && CPU != "help")
    reportFatalUsageError(Twine("unknown TMS340 CPU '") + CPU + "'");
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

static MCCodeEmitter *createTMS340MCCodeEmitter(const MCInstrInfo &MII,
                                                MCContext &Ctx) {
  return new TMS340MCCodeEmitter(MII, *Ctx.getRegisterInfo());
}

static MCAsmBackend *createTMS340AsmBackend(const Target &,
                                            const MCSubtargetInfo &STI,
                                            const MCRegisterInfo &,
                                            const MCTargetOptions &) {
  if (!STI.getTargetTriple().isOSBinFormatELF())
    return nullptr;
  return new TMS340AsmBackend();
}

extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340TargetMC() {
  Target &T = getTheTMS340Target();
  RegisterMCAsmInfo<TMS340MCAsmInfo> AsmInfo(T);
  TargetRegistry::RegisterMCInstrInfo(T, createTMS340MCInstrInfo);
  TargetRegistry::RegisterMCRegInfo(T, createTMS340MCRegisterInfo);
  TargetRegistry::RegisterMCSubtargetInfo(T, createTMS340MCSubtargetInfo);
  TargetRegistry::RegisterMCInstPrinter(T, createTMS340InstPrinter);
  TargetRegistry::RegisterMCCodeEmitter(T, createTMS340MCCodeEmitter);
  TargetRegistry::RegisterMCAsmBackend(T, createTMS340AsmBackend);
}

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
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCFixup.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstPrinter.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCValue.h"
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
constexpr MCFixupKind fixup_tms340_bitaddr32 = FirstTargetFixupKind;
constexpr unsigned R_TMS340_BIT32 = 1;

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
  void printShortLoopTarget(const MCInst *MI, unsigned OpNo, raw_ostream &OS);
  void printRelativeTarget(const MCInst *MI, unsigned OpNo, raw_ostream &OS);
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
  uint32_t getOperandBitOffset(const MCInst &MI, unsigned OpNo,
                               const MCSubtargetInfo &STI) const;
  void encodeShortLoopTarget(const MCInst &MI, unsigned OpNo, APInt &Value,
                             SmallVectorImpl<MCFixup> &Fixups,
                             const MCSubtargetInfo &STI) const;
  void encodeBitAddress(const MCInst &MI, unsigned OpNo, APInt &Value,
                        SmallVectorImpl<MCFixup> &Fixups,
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
  bool needsRelocateWithSymbol(const MCValue &, unsigned Type) const override;
};

class TMS340AsmBackend : public MCAsmBackend {
public:
  TMS340AsmBackend() : MCAsmBackend(llvm::endianness::little) {}

  std::unique_ptr<MCObjectTargetWriter>
  createObjectTargetWriter() const override;
  MCFixupKindInfo getFixupKindInfo(MCFixupKind Kind) const override;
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
  else if (Op.isExpr())
    MAI.printExpr(OS, *Op.getExpr());
  else
    OS << Op.getImm();
}

void TMS340InstPrinter::printShortLoopTarget(const MCInst *MI, unsigned OpNo,
                                             raw_ostream &OS) {
  if (MI->getOperand(OpNo).getImm() == TMS340::DSJSBackwardZero)
    OS << "$+16, B";
  else
    printRelativeTarget(MI, OpNo, OS);
}

void TMS340InstPrinter::printRelativeTarget(const MCInst *MI, unsigned OpNo,
                                            raw_ostream &OS) {
  const int64_t Size = MII.get(MI->getOpcode()).getSize();
  const int64_t Bits = (MI->getOperand(OpNo).getImm() + Size / 2) * 16;
  OS << '$';
  if (Bits > 0)
    OS << '+';
  if (Bits)
    OS << Bits;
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

void TMS340MCCodeEmitter::encodeShortLoopTarget(const MCInst &MI, unsigned OpNo,
                                                APInt &Value,
                                                SmallVectorImpl<MCFixup> &,
                                                const MCSubtargetInfo &) const {
  const int64_t Offset = MI.getOperand(OpNo).getImm();
  Value = Offset < 0 ? 0x20 | (-Offset & 0x1f) : Offset;
}

void TMS340MCCodeEmitter::encodeBitAddress(const MCInst &MI, unsigned OpNo,
                                           APInt &Value,
                                           SmallVectorImpl<MCFixup> &Fixups,
                                           const MCSubtargetInfo &STI) const {
  const MCOperand &Op = MI.getOperand(OpNo);
  if (Op.isImm()) {
    Value = static_cast<uint64_t>(Op.getImm());
    return;
  }
  const unsigned BitOffset = getOperandBitOffset(MI, OpNo, STI);
  assert(BitOffset % 8 == 0 &&
         "bit address must be byte aligned in the object");
  Fixups.push_back(
      MCFixup::create(BitOffset / 8, Op.getExpr(), fixup_tms340_bitaddr32));
  Value = 0;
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

unsigned TMS340ELFObjectWriter::getRelocType(const MCFixup &Fixup,
                                             const MCValue &,
                                             bool IsPCRel) const {
  assert(Fixup.getKind() == fixup_tms340_bitaddr32 && !IsPCRel);
  return R_TMS340_BIT32;
}

bool TMS340ELFObjectWriter::needsRelocateWithSymbol(const MCValue &,
                                                    unsigned Type) const {
  // Rebasing onto a section symbol would add a byte offset to a bit addend.
  return Type == R_TMS340_BIT32;
}

std::unique_ptr<MCObjectTargetWriter>
TMS340AsmBackend::createObjectTargetWriter() const {
  return std::make_unique<TMS340ELFObjectWriter>();
}

MCFixupKindInfo TMS340AsmBackend::getFixupKindInfo(MCFixupKind Kind) const {
  if (Kind == fixup_tms340_bitaddr32)
    return {"fixup_tms340_bitaddr32", 0, 32, 0};
  return MCAsmBackend::getFixupKindInfo(Kind);
}

void TMS340AsmBackend::applyFixup(const MCFragment &F, const MCFixup &Fixup,
                                  const MCValue &Target, uint8_t *Data,
                                  uint64_t Value, bool IsResolved) {
  if (Fixup.getKind() != fixup_tms340_bitaddr32) {
    getContext().reportError(Fixup.getLoc(), "TMS340 fixups are not supported");
    return;
  }
  if (Target.getSubSym()) {
    getContext().reportError(
        Fixup.getLoc(),
        "bit address relocation requires one symbol and a constant addend");
    return;
  }
  if (IsResolved && !isUInt<32>(Value)) {
    getContext().reportError(Fixup.getLoc(),
                             "bit address does not fit in unsigned 32 bits");
    return;
  }
  if (!IsResolved && !isInt<32>(Target.getConstant())) {
    getContext().reportError(
        Fixup.getLoc(), "bit address addend does not fit in signed 32 bits");
    return;
  }
  maybeAddReloc(F, Fixup, Target, Value, IsResolved);
  support::endian::write32le(Data, static_cast<uint32_t>(Value));
}

#include "TMS340GenAsmWriter.inc"
#define GET_OPERAND_BIT_OFFSET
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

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
#include "llvm/ADT/STLExtras.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/MC/MCAsmBackend.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCAssembler.h"
#include "llvm/MC/MCCodeEmitter.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCELFObjectWriter.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCFixup.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstPrinter.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCObjectWriter.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSection.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCSymbol.h"
#include "llvm/MC/MCValue.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/EndianStream.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"

#define GET_INSTRINFO_MC_DESC
#define ENABLE_INSTR_PREDICATE_VERIFIER
#include "TMS340GenInstrInfo.inc"

#define GET_REGINFO_MC_DESC
#include "TMS340GenRegisterInfo.inc"

#define GET_SUBTARGETINFO_MC_DESC
#include "TMS340GenSubtargetInfo.inc"

using namespace llvm;

using TMS340::fixup_tms340_bitaddr32;
using TMS340::fixup_tms340_complement32;
using TMS340::fixup_tms340_dsjs;
using TMS340::fixup_tms340_rel16;
using TMS340::fixup_tms340_rel16_relax;
using TMS340::fixup_tms340_rel8;

static bool isRelativeBranchFixup(MCFixupKind Kind) {
  return Kind == fixup_tms340_rel16 || Kind == fixup_tms340_dsjs ||
         Kind == fixup_tms340_rel8 || Kind == fixup_tms340_rel16_relax;
}

static unsigned encodeShortLoopOffset(int64_t Offset) {
  return Offset < 0 ? 0x20 | (-Offset & 0x1f) : Offset;
}

namespace {
constexpr unsigned RelaxedRelativeJump = 1;
constexpr unsigned Bit32Relocation = 1;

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
  void printRegisterList(const MCInst *MI, unsigned OpNo, raw_ostream &OS);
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
  void encodeRelativeTarget(const MCInst &MI, unsigned OpNo, APInt &Value,
                            SmallVectorImpl<MCFixup> &Fixups,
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
  const bool UseTICOFF;
  const bool IsTMS34020;

public:
  TMS340AsmBackend(bool UseTICOFF, bool IsTMS34020)
      : MCAsmBackend(llvm::endianness::little), UseTICOFF(UseTICOFF),
        IsTMS34020(IsTMS34020) {}

  std::unique_ptr<MCObjectWriter>
  createObjectWriter(raw_pwrite_stream &OS) const override;
  std::unique_ptr<MCObjectTargetWriter>
  createObjectTargetWriter() const override;
  MCFixupKindInfo getFixupKindInfo(MCFixupKind Kind) const override;
  std::optional<bool> evaluateFixup(const MCFragment &F, MCFixup &Fixup,
                                    MCValue &Target, uint64_t &Value) override;
  void applyRelativeBranchFixup(const MCFixup &Fixup, const MCValue &Target,
                                uint8_t *Data, uint64_t Value, bool IsResolved);
  void applyFixup(const MCFragment &, const MCFixup &Fixup, const MCValue &,
                  uint8_t *, uint64_t, bool) override;
  bool mayNeedRelaxation(unsigned Opcode, ArrayRef<MCOperand> Operands,
                         const MCSubtargetInfo &STI) const override;
  bool fixupNeedsRelaxationAdvanced(const MCFragment &, const MCFixup &Fixup,
                                    const MCValue &, uint64_t Value,
                                    bool Resolved) const override;
  void relaxInstruction(MCInst &Inst,
                        const MCSubtargetInfo &STI) const override;
  unsigned getMaximumNopSize(const MCSubtargetInfo &) const override {
    return 2;
  }
  bool writeNopData(raw_ostream &OS, uint64_t Count,
                    const MCSubtargetInfo *) const override;
};
} // namespace

bool TMS340AsmBackend::writeNopData(raw_ostream &OS, uint64_t Count,
                                    const MCSubtargetInfo *) const {
  if (Count % 2)
    return false;
  uint64_t Words = Count / 2;
  if (UseTICOFF && Words > 1 && Words <= 128) {
    support::endian::write<uint16_t>(OS, 0xc000 | (Words - 1),
                                     llvm::endianness::little);
    --Words;
  }
  for (uint64_t I = 0; I != Words; ++I)
    support::endian::write<uint16_t>(OS, 0x0300, llvm::endianness::little);
  return true;
}

TMS340MCAsmInfo::TMS340MCAsmInfo(const Triple &, const MCTargetOptions &Options)
    : MCAsmInfo(Options) {
  CodePointerSize = 4;
  CalleeSaveStackSlotSize = 4;
  MinInstAlignment = 2;
  MaxInstLength = 10;
  CommentString = ";";
  GlobalDirective = "\t.global\t";
  Data16bitsDirective = "\t.word\t";
  PrintSwitchToSectionFn = [](const MCAsmInfo &, const MCSection &Section,
                              uint32_t, const Triple &, raw_ostream &OS) {
    StringRef Name = Section.getName();
    if (Name == ".text" || Name == ".data")
      OS << '\t' << Name << '\n';
    else
      OS << "\t.sect\t\"" << Name << "\"\n";
  };
  HasDotTypeDotSizeDirective = false;
  HasFunctionAlignment = false;
  HasAddrsigDirective = false;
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

void TMS340InstPrinter::printRegisterList(const MCInst *MI, unsigned OpNo,
                                          raw_ostream &OS) {
  const uint16_t Mask = MI->getOperand(OpNo).getImm();
  if (Mask == 0xffff)
    return;

  const unsigned Pointer = MRI.getEncodingValue(MI->getOperand(0).getReg());
  const uint16_t Registers =
      MI->getOpcode() == TMS340::MMTM ? reverseBits(Mask) : Mask;
  if (!Mask || (Registers & (1u << (Pointer & 0xf)))) {
    OS << ", " << Mask;
    return;
  }

  const MCRegisterClass &Regs = MRI.getRegClass(TMS340::GR32RegClassID);
  for (unsigned Index = 0; Index != 16; ++Index) {
    if (Registers & (1u << Index))
      OS << ", " << getRegisterName(Regs.getRegister((Pointer & 0x10) | Index));
  }
}

void TMS340InstPrinter::printShortLoopTarget(const MCInst *MI, unsigned OpNo,
                                             raw_ostream &OS) {
  const MCOperand &Op = MI->getOperand(OpNo);
  if (Op.isImm() && Op.getImm() == TMS340::DSJSBackwardZero)
    OS << "$+16, B";
  else
    printRelativeTarget(MI, OpNo, OS);
}

void TMS340InstPrinter::printRelativeTarget(const MCInst *MI, unsigned OpNo,
                                            raw_ostream &OS) {
  const MCOperand &Op = MI->getOperand(OpNo);
  if (Op.isExpr()) {
    MAI.printExpr(OS, *Op.getExpr());
    return;
  }
  const int64_t Size = MII.get(MI->getOpcode()).getSize();
  const int64_t Bits = (Op.getImm() + Size / 2) * 16;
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
  const MCOperand &Imm = MI->getOperand(MI->getNumOperands() - 1);
  if (Imm.isExpr() || isInt<16>(Imm.getImm()))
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

void TMS340MCCodeEmitter::encodeRelativeTarget(const MCInst &MI, unsigned OpNo,
                                               APInt &Value,
                                               SmallVectorImpl<MCFixup> &Fixups,
                                               const MCSubtargetInfo &) const {
  const MCOperand &Op = MI.getOperand(OpNo);
  if (Op.isImm()) {
    Value = static_cast<uint64_t>(Op.getImm());
    return;
  }
  const bool IsShort = MII.get(MI.getOpcode()).getSize() == 2;
  MCFixupKind Kind = fixup_tms340_rel8;
  if (!IsShort)
    Kind = MI.getFlags() & RelaxedRelativeJump ? fixup_tms340_rel16_relax
                                               : fixup_tms340_rel16;
  Fixups.push_back(
      MCFixup::create(IsShort ? 0 : 2, Op.getExpr(), Kind, /*PCRel=*/true));
  Value = 0;
}

void TMS340MCCodeEmitter::encodeShortLoopTarget(
    const MCInst &MI, unsigned OpNo, APInt &Value,
    SmallVectorImpl<MCFixup> &Fixups, const MCSubtargetInfo &) const {
  const MCOperand &Op = MI.getOperand(OpNo);
  if (Op.isImm()) {
    Value = encodeShortLoopOffset(Op.getImm());
    return;
  }
  Fixups.push_back(MCFixup::create(0, Op.getExpr(), fixup_tms340_dsjs,
                                   /*PCRel=*/true));
  Value = 0;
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
    const MCInst &MI, unsigned OpNo, APInt &Value,
    SmallVectorImpl<MCFixup> &Fixups, const MCSubtargetInfo &STI) const {
  const MCOperand &Op = MI.getOperand(OpNo);
  if (Op.isImm()) {
    Value = ~static_cast<uint32_t>(Op.getImm());
    return;
  }
  const unsigned Offset = getOperandBitOffset(MI, OpNo, STI);
  assert(Offset % 8 == 0 && "complemented operand must be byte aligned");
  Fixups.push_back(
      MCFixup::create(Offset / 8, Op.getExpr(), fixup_tms340_complement32));
  Value = 0;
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
  return Bit32Relocation;
}

bool TMS340ELFObjectWriter::needsRelocateWithSymbol(const MCValue &,
                                                    unsigned Type) const {
  // Rebasing onto a section symbol would add a byte offset to a bit addend.
  return Type == Bit32Relocation;
}

std::unique_ptr<MCObjectWriter>
TMS340AsmBackend::createObjectWriter(raw_pwrite_stream &OS) const {
  if (UseTICOFF)
    return createTMS340COFFObjectWriter(OS, IsTMS34020);
  return MCAsmBackend::createObjectWriter(OS);
}

std::unique_ptr<MCObjectTargetWriter>
TMS340AsmBackend::createObjectTargetWriter() const {
  return std::make_unique<TMS340ELFObjectWriter>();
}

MCFixupKindInfo TMS340AsmBackend::getFixupKindInfo(MCFixupKind Kind) const {
  if (Kind == fixup_tms340_bitaddr32)
    return {"fixup_tms340_bitaddr32", 0, 32, 0};
  if (Kind == fixup_tms340_complement32)
    return {"fixup_tms340_complement32", 0, 32, 0};
  if (Kind == fixup_tms340_rel16)
    return {"fixup_tms340_rel16", 0, 16, 0};
  if (Kind == fixup_tms340_dsjs)
    return {"fixup_tms340_dsjs", 5, 6, 0};
  if (Kind == fixup_tms340_rel8)
    return {"fixup_tms340_rel8", 0, 8, 0};
  if (Kind == fixup_tms340_rel16_relax)
    return {"fixup_tms340_rel16_relax", 0, 16, 0};
  if (TMS340::isPackedFieldFixup(Kind)) {
    const unsigned Shift = TMS340::getPackedFieldShift(Kind);
    if (Kind >= TMS340::fixup_tms340_field32_cont)
      return {"fixup_tms340_field32_cont", 0, static_cast<uint8_t>(24 + Shift),
              0};
    return {"fixup_tms340_field32_start", static_cast<uint8_t>(Shift),
            static_cast<uint8_t>(8 - Shift), 0};
  }
  return MCAsmBackend::getFixupKindInfo(Kind);
}

std::optional<bool> TMS340AsmBackend::evaluateFixup(const MCFragment &F,
                                                    MCFixup &Fixup,
                                                    MCValue &Target,
                                                    uint64_t &Value) {
  if (!isRelativeBranchFixup(Fixup.getKind()))
    return std::nullopt;

  Value = Target.getConstant();
  if (const MCSymbol *Symbol = Target.getAddSym()) {
    if (Target.getSubSym() || !Symbol->isInSection() ||
        &Symbol->getSection() != F.getParent())
      return false;
    auto SymbolAddress =
        UseTICOFF ? getTMS340COFFSymbolBitAddress(Asm->getWriter(), *Symbol)
                  : std::optional<uint64_t>(Asm->getSymbolOffset(*Symbol) * 8);
    if (!SymbolAddress)
      return false;
    if (Asm->getStretch() &&
        Symbol->getFragment()->getLayoutOrder() > F.getLayoutOrder())
      *SymbolAddress += Asm->getStretch() * 8;
    Value += *SymbolAddress;
  } else if (!Target.isAbsolute()) {
    return false;
  }

  // The fixup is on the last word. PC' points just past that word.
  Value -= (Asm->getFragmentOffset(F) + Fixup.getOffset() + 2) * 8;
  return true;
}

void TMS340AsmBackend::applyRelativeBranchFixup(const MCFixup &Fixup,
                                                const MCValue &Target,
                                                uint8_t *Data, uint64_t Value,
                                                bool IsResolved) {
  if (!IsResolved) {
    getContext().reportError(
        Fixup.getLoc(),
        "relative jump target must be defined in the same section");
    return;
  }
  if (Target.isAbsolute() && !isUInt<32>(Target.getConstant())) {
    getContext().reportError(Fixup.getLoc(),
                             "bit address does not fit in unsigned 32 bits");
    return;
  }
  const int64_t Bits = static_cast<int64_t>(Value);
  if (Bits % 16) {
    getContext().reportError(Fixup.getLoc(),
                             "branch target must be aligned to 16 bits");
    return;
  }

  const int64_t Words = Bits / 16;
  if (Fixup.getKind() == fixup_tms340_rel8) {
    if (Words == 0)
      support::endian::write16le(Data, 0x0300); // NOP
    else if (Words >= -127 && Words <= 127)
      Data[0] = static_cast<uint8_t>(Words);
    else
      getContext().reportError(Fixup.getLoc(),
                               "short jump displacement is out of range");
    return;
  }
  if (Fixup.getKind() == fixup_tms340_dsjs) {
    if (Words < -31 || Words > 31) {
      getContext().reportError(
          Fixup.getLoc(), "DSJS displacement must be between -31 and 31 words");
      return;
    }
    const uint16_t Word = support::endian::read16le(Data);
    support::endian::write16le(Data,
                               Word | (encodeShortLoopOffset(Words) << 5));
    return;
  }
  if (!isInt<16>(Words)) {
    getContext().reportError(
        Fixup.getLoc(),
        "relative jump displacement does not fit signed 16 bits");
    return;
  }
  support::endian::write16le(Data, static_cast<uint16_t>(Words));
}

void TMS340AsmBackend::applyFixup(const MCFragment &F, const MCFixup &Fixup,
                                  const MCValue &Target, uint8_t *Data,
                                  uint64_t Value, bool IsResolved) {
  if (isRelativeBranchFixup(Fixup.getKind())) {
    const auto Kind = Fixup.getKind();
    if (UseTICOFF && !IsResolved &&
        (Kind == fixup_tms340_rel16 || Kind == fixup_tms340_rel16_relax)) {
      maybeAddReloc(F, Fixup, Target, Value, IsResolved);
      support::endian::write16le(Data, static_cast<int64_t>(Value) / 16);
      return;
    }
    applyRelativeBranchFixup(Fixup, Target, Data, Value, IsResolved);
    return;
  }
  if (UseTICOFF &&
      (Fixup.getKind() == FK_Data_2 || Fixup.getKind() == FK_Data_4)) {
    maybeAddReloc(F, Fixup, Target, Value, IsResolved);
    if (Fixup.getKind() == FK_Data_2)
      support::endian::write16le(Data, Value);
    else
      support::endian::write32le(Data, Value);
    return;
  }
  if (UseTICOFF && TMS340::isPackedFieldFixup(Fixup.getKind())) {
    if (IsResolved && !isUInt<32>(Value) &&
        !isInt<32>(static_cast<int64_t>(Value))) {
      getContext().reportError(Fixup.getLoc(),
                               "TI field value does not fit in 32 bits");
      return;
    }
    maybeAddReloc(F, Fixup, Target, Value, IsResolved);
    const unsigned Shift = TMS340::getPackedFieldShift(Fixup.getKind());
    if (Fixup.getKind() >= TMS340::fixup_tms340_field32_cont) {
      uint32_t Mask = maskTrailingOnes<uint32_t>(24 + Shift);
      uint32_t Existing = support::endian::read32le(Data);
      support::endian::write32le(Data, (Existing & ~Mask) |
                                           ((Value >> (8 - Shift)) & Mask));
    } else {
      uint8_t Mask = maskTrailingOnes<uint8_t>(Shift);
      Data[0] = (Data[0] & Mask) | static_cast<uint8_t>(Value << Shift);
    }
    return;
  }
  if (UseTICOFF && Fixup.getKind() == fixup_tms340_complement32) {
    if (IsResolved && !isUInt<32>(Value) &&
        !isInt<32>(static_cast<int64_t>(Value))) {
      getContext().reportError(Fixup.getLoc(),
                               "immediate does not fit in 32 bits");
      return;
    }
    maybeAddReloc(F, Fixup, Target, Value, IsResolved);
    support::endian::write32le(Data, ~static_cast<uint32_t>(Value));
    return;
  }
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

bool TMS340AsmBackend::mayNeedRelaxation(unsigned Opcode,
                                         ArrayRef<MCOperand> Operands,
                                         const MCSubtargetInfo &) const {
  if (Operands.empty() || !Operands.front().isExpr())
    return false;
  // A forced long instruction must keep its encoding under -mc-relax-all.
  return llvm::is_contained(TMS340::ShortJumpOpcodes, Opcode) ||
         (!Asm->getRelaxAll() &&
          llvm::is_contained(TMS340::LongJumpOpcodes, Opcode));
}

bool TMS340AsmBackend::fixupNeedsRelaxationAdvanced(const MCFragment &,
                                                    const MCFixup &Fixup,
                                                    const MCValue &,
                                                    uint64_t Value,
                                                    bool Resolved) const {
  const int64_t Bits = static_cast<int64_t>(Value);
  if (!Resolved)
    return UseTICOFF && Fixup.getKind() == fixup_tms340_rel8;
  if (Bits % 16)
    return false;
  const int64_t Words = Bits / 16;
  if (Fixup.getKind() == fixup_tms340_rel8)
    return Words < -127 || Words > 127;
  return Fixup.getKind() == fixup_tms340_rel16_relax && !isInt<16>(Words);
}

void TMS340AsmBackend::relaxInstruction(MCInst &Inst,
                                        const MCSubtargetInfo &) const {
  const ArrayRef<unsigned> Short = TMS340::ShortJumpOpcodes;
  if (const auto *I = llvm::find(Short, Inst.getOpcode()); I != Short.end()) {
    const unsigned Condition = I - Short.begin();
    if (Asm->getRelaxAll()) {
      Inst.setOpcode(TMS340::AbsoluteJumpOpcodes[Condition]);
    } else {
      Inst.setOpcode(TMS340::LongJumpOpcodes[Condition]);
      Inst.setFlags(Inst.getFlags() | RelaxedRelativeJump);
    }
    return;
  }
  const ArrayRef<unsigned> Long = TMS340::LongJumpOpcodes;
  const auto *const I = llvm::find(Long, Inst.getOpcode());
  assert(I != Long.end() && "expected a relative conditional jump");
  Inst.setOpcode(TMS340::AbsoluteJumpOpcodes[I - Long.begin()]);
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
  return new TMS340AsmBackend(STI.hasFeature(TMS340::FeatureTICOFF),
                              STI.hasFeature(TMS340::FeatureTMS34020));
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

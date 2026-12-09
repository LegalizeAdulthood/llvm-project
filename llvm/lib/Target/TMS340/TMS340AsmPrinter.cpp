//===-- TMS340CodeGen.cpp - TMS34010 leaf code generation
//------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Module.h"
#include "llvm/InitializePasses.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCSymbol.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Target/TargetLoweringObjectFile.h"
#include <algorithm>

using namespace llvm;

namespace llvm {
void initializeTMS340AsmPrinterPass(PassRegistry &);
}

namespace {
class TMS340AsmPrinter : public AsmPrinter {
public:
  static char ID;
  TMS340AsmPrinter(TargetMachine &TM, std::unique_ptr<MCStreamer> Streamer)
      : AsmPrinter(TM, std::move(Streamer), ID) {}

  StringRef getPassName() const override { return "TMS340 Assembly Printer"; }
  void emitStartOfAsmFile(Module &M) override;
  void emitInstruction(const MachineInstr *MI) override;
  void emitGlobalVariable(const GlobalVariable *GV) override;

private:
  const MCExpr *lowerNativeAddress(const Constant &Value);
};

} // namespace

void TMS340AsmPrinter::emitStartOfAsmFile(Module &M) {
  if (!OutStreamer->hasRawTextSupport())
    return;

  // TI's assembler requires an explicit declaration for external call targets.
  for (const Function &F : M)
    if (F.isDeclaration() && !F.isIntrinsic() && !F.use_empty())
      OutStreamer->emitSymbolAttribute(getSymbol(&F), MCSA_Global);
  for (const GlobalVariable &GV : M.globals())
    if (GV.isDeclaration() && !GV.use_empty())
      OutStreamer->emitSymbolAttribute(getSymbol(&GV), MCSA_Global);
}

static unsigned getFieldMoveOpcode(unsigned Opcode) {
  switch (Opcode) {
  case TMS340::LoadNarrowGlobal:
    return TMS340::MOVEar;
  case TMS340::StoreNarrowGlobal:
    return TMS340::MOVEra;
  case TMS340::LoadNarrowFrame:
    return TMS340::MOVEmor;
  case TMS340::StoreNarrowFrame:
    return TMS340::MOVErmo;
  case TMS340::LoadNarrowIndirect:
    return TMS340::MOVEmr;
  case TMS340::StoreNarrowIndirect:
    return TMS340::MOVErm;
  default:
    return Opcode;
  }
}

static unsigned getCompareOpcode(unsigned Opcode) {
  switch (Opcode) {
  case TMS340::CmpRegBranch:
    return TMS340::CMPrr;
  case TMS340::CmpWordBranch:
    return TMS340::CMPIW;
  case TMS340::CmpLongBranch:
    return TMS340::CMPIL;
  default:
    return 0;
  }
}

void TMS340AsmPrinter::emitInstruction(const MachineInstr *MI) {
  TMS340_MC::verifyInstructionPredicates(MI->getOpcode(),
                                         getSubtargetInfo().getFeatureBits());
  unsigned Opcode = getFieldMoveOpcode(MI->getOpcode());
  bool UsesField0 = Opcode != MI->getOpcode();
  unsigned NumOperands = MI->getNumExplicitOperands();
  if (unsigned Compare = getCompareOpcode(Opcode)) {
    MCInst Cmp;
    Cmp.setOpcode(Compare);
    Cmp.addOperand(MCOperand::createReg(MI->getOperand(2).getReg()));
    const MachineOperand &RHS = MI->getOperand(3);
    Cmp.addOperand(RHS.isReg() ? MCOperand::createReg(RHS.getReg())
                               : MCOperand::createImm(RHS.getImm()));
    EmitToStreamer(*OutStreamer, Cmp);
    Opcode = TMS340::ShortJumpOpcodes[MI->getOperand(1).getImm()];
    NumOperands = 1;
  }
  if (UsesField0) {
    // Keeping SETF and MOVE together avoids carrying a field-0 setting
    // across scheduling, a call, or another narrow access.
    NumOperands -= 2;
    MCInst SetField;
    SetField.setOpcode(TMS340::SETF);
    SetField.addOperand(
        MCOperand::createImm(MI->getOperand(NumOperands).getImm()));
    SetField.addOperand(
        MCOperand::createImm(MI->getOperand(NumOperands + 1).getImm()));
    SetField.addOperand(MCOperand::createImm(0));
    EmitToStreamer(*OutStreamer, SetField);
  }

  MCInst Inst;
  Inst.setOpcode(Opcode);
  for (unsigned I = 0; I < NumOperands; ++I) {
    const MachineOperand &MO = MI->getOperand(I);
    if (MO.isReg())
      Inst.addOperand(MCOperand::createReg(MO.getReg()));
    else if (MO.isImm())
      Inst.addOperand(MCOperand::createImm(MO.getImm()));
    else if (MO.isMBB())
      Inst.addOperand(MCOperand::createExpr(
          MCSymbolRefExpr::create(MO.getMBB()->getSymbol(), OutContext)));
    else if (MO.isGlobal()) {
      const MCExpr *Expr =
          MCSymbolRefExpr::create(getSymbol(MO.getGlobal()), OutContext);
      if (MO.getOffset())
        Expr = MCBinaryExpr::createAdd(
            Expr, MCConstantExpr::create(MO.getOffset(), OutContext),
            OutContext);
      Inst.addOperand(MCOperand::createExpr(Expr));
    } else if (!MO.isRegMask())
      reportFatalUsageError("unsupported TMS340 machine operand");
  }
  if (UsesField0)
    Inst.addOperand(MCOperand::createImm(0));
  EmitToStreamer(*OutStreamer, Inst);
}

const MCExpr *TMS340AsmPrinter::lowerNativeAddress(const Constant &Value) {
  const auto *ToInt = dyn_cast<ConstantExpr>(&Value);
  APInt BitRemainder(32, 0);
  if (ToInt && ToInt->getOpcode() == Instruction::Add) {
    const auto *Addend = dyn_cast<ConstantInt>(ToInt->getOperand(1));
    if (!Addend)
      return nullptr;
    BitRemainder = Addend->getValue();
    ToInt = dyn_cast<ConstantExpr>(ToInt->getOperand(0));
  }
  if (!ToInt || ToInt->getOpcode() != Instruction::PtrToInt)
    return nullptr;
  const auto *Cast = dyn_cast<ConstantExpr>(ToInt->getOperand(0));
  if (!Cast || Cast->getOpcode() != Instruction::AddrSpaceCast ||
      Cast->getType()->getPointerAddressSpace() != 1 ||
      Cast->getOperand(0)->getType()->getPointerAddressSpace() != 0)
    return nullptr;

  APInt Offset(32, 0);
  const llvm::Value *Base =
      Cast->getOperand(0)->stripAndAccumulateConstantOffsets(
          getDataLayout(), Offset, /*AllowNonInbounds=*/true);
  const auto *Global = dyn_cast<GlobalValue>(Base);
  if (!Global)
    return nullptr;
  const MCExpr *Symbol = MCSymbolRefExpr::create(getSymbol(Global), OutContext);
  APInt Bits = (Offset << 3) + BitRemainder;
  if (Bits.isZero())
    return Symbol;
  return MCBinaryExpr::createAdd(
      Symbol, MCConstantExpr::create(Bits.getSExtValue(), OutContext),
      OutContext);
}

void TMS340AsmPrinter::emitGlobalVariable(const GlobalVariable *GV) {
  if (!GV->hasInitializer() || emitSpecialLLVMGlobal(GV))
    return;

  const Constant *Init = GV->getInitializer();
  auto *Array = dyn_cast<ArrayType>(Init->getType());
  Type *Elem = Array ? Array->getElementType() : Init->getType();
  unsigned Bits = Elem->isIntegerTy() ? Elem->getIntegerBitWidth() : 0;
  if (Bits != 8 && Bits != 16 && Bits != 32)
    reportFatalUsageError("unsupported TMS340 global element type");
  uint64_t Count = Array ? Array->getNumElements() : 1;
  if (Count > UINT32_MAX / Bits)
    reportFatalUsageError("TMS340 global exceeds the native address range");
  uint64_t Size = Bits * Count;
  Align Requested = getGVAlignment(GV, GV->getDataLayout());
  if (GV->hasSection() || GV->getAddressSpace() || GV->isThreadLocal() ||
      (!GV->hasExternalLinkage() && !GV->hasLocalLinkage()) ||
      Requested > Align(4))
    reportFatalUsageError("unsupported TMS340 integer global attributes");

  Align Alignment = std::max(Requested, Bits == 32 ? Align(4) : Align(2));

  MCSymbol *Symbol = getSymbol(GV);
  emitLinkage(GV, Symbol);
  if (OutStreamer->hasRawTextSupport()) {
    OutStreamer->emitRawText(Twine("\t.bss\t") + Symbol->getName() + ", " +
                             Twine(Size) + ", " + Twine(Alignment.value() * 8));
  } else {
    OutStreamer->pushSection();
    OutStreamer->switchSection(getObjFileLowering().getBSSSection());
    OutStreamer->emitValueToAlignment(Alignment);
    OutStreamer->emitLabel(Symbol);
    OutStreamer->emitZeros(Size / 8);
    OutStreamer->popSection();
  }

  if (Init->isNullValue() || !Size)
    return;

  // TI's ROM-model record contains a size in 16-bit words followed by
  // a 32-bit destination bit address and the initial value.
  OutStreamer->switchSection(OutContext.getELFSection(
      ".cinit", ELF::SHT_PROGBITS, ELF::SHF_ALLOC | ELF::SHF_WRITE));
  auto GetElement = [&](unsigned Index) -> const Constant * {
    return Array ? Init->getAggregateElement(Index) : Init;
  };
  auto GetBits = [](const Constant *Value) -> uint64_t {
    if (const auto *Int = dyn_cast_or_null<ConstantInt>(Value))
      return Int->getZExtValue();
    if (isa_and_nonnull<UndefValue>(Value))
      return 0;
    reportFatalUsageError("unsupported TMS340 integer initializer");
  };

  unsigned MaxElements = UINT16_MAX * 16 / Bits;
  for (unsigned Start = 0; Start < Count;) {
    unsigned Length = std::min<uint64_t>(Count - Start, MaxElements);
    OutStreamer->emitInt16(divideCeil(Length * Bits, 16));
    const MCExpr *Dest = MCSymbolRefExpr::create(Symbol, OutContext);
    if (Start)
      Dest = MCBinaryExpr::createAdd(
          Dest, MCConstantExpr::create(uint64_t(Start) * Bits, OutContext),
          OutContext);
    OutStreamer->emitValue(Dest, 4);

    unsigned End = Start + Length;
    if (Bits == 8) {
      for (; Start < End; Start += 2) {
        uint64_t Value = GetBits(GetElement(Start));
        if (Start + 1 < End)
          Value |= GetBits(GetElement(Start + 1)) << 8;
        OutStreamer->emitInt16(Value);
      }
      Start = End;
    } else {
      for (; Start < End; ++Start) {
        const Constant *Value = GetElement(Start);
        if (const MCExpr *Address =
                Bits == 32 && Value ? lowerNativeAddress(*Value) : nullptr)
          OutStreamer->emitValue(Address, 4);
        else
          OutStreamer->emitIntValue(GetBits(Value), Bits / 8);
      }
    }
  }
}

char TMS340AsmPrinter::ID = 0;

INITIALIZE_PASS(TMS340AsmPrinter, "tms340-asm-printer",
                "TMS340 Assembly Printer", false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeTMS340AsmPrinter() {
  RegisterAsmPrinter<TMS340AsmPrinter> X(getTheTMS340Target());
}

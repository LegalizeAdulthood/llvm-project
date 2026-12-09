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
    else if (MO.isGlobal() && !MO.getOffset())
      Inst.addOperand(MCOperand::createExpr(
          MCSymbolRefExpr::create(getSymbol(MO.getGlobal()), OutContext)));
    else if (!MO.isRegMask())
      reportFatalUsageError("unsupported TMS340 machine operand");
  }
  if (UsesField0)
    Inst.addOperand(MCOperand::createImm(0));
  EmitToStreamer(*OutStreamer, Inst);
}

void TMS340AsmPrinter::emitGlobalVariable(const GlobalVariable *GV) {
  if (!GV->hasInitializer() || emitSpecialLLVMGlobal(GV))
    return;

  const auto *Init = dyn_cast<ConstantInt>(GV->getInitializer());
  unsigned Bits = Init ? Init->getBitWidth() : 0;
  if (Bits != 8 && Bits != 16 && Bits != 32)
    reportFatalUsageError("unsupported TMS340 integer global width");
  Align Requested = getGVAlignment(GV, GV->getDataLayout());
  if (GV->isConstant() || GV->hasSection() || GV->getAddressSpace() ||
      GV->isThreadLocal() ||
      (!GV->hasExternalLinkage() && !GV->hasLocalLinkage()) ||
      Requested > Align(4))
    reportFatalUsageError("unsupported TMS340 integer global attributes");

  Align Alignment = std::max(Requested, Bits == 32 ? Align(4) : Align(2));

  MCSymbol *Symbol = getSymbol(GV);
  emitLinkage(GV, Symbol);
  if (OutStreamer->hasRawTextSupport()) {
    OutStreamer->emitRawText(Twine("\t.bss\t") + Symbol->getName() + ", " +
                             Twine(Bits) + ", " + Twine(Alignment.value() * 8));
  } else {
    OutStreamer->pushSection();
    OutStreamer->switchSection(getObjFileLowering().getBSSSection());
    OutStreamer->emitValueToAlignment(Alignment);
    OutStreamer->emitLabel(Symbol);
    OutStreamer->emitZeros(Bits / 8);
    OutStreamer->popSection();
  }

  if (Init->isZero())
    return;

  // TI's ROM-model record contains a size in 16-bit words followed by
  // a 32-bit destination bit address and the initial value.
  OutStreamer->switchSection(OutContext.getELFSection(
      ".cinit", ELF::SHT_PROGBITS, ELF::SHF_ALLOC | ELF::SHF_WRITE));
  unsigned Words = divideCeil(Bits, 16);
  OutStreamer->emitInt16(Words);
  OutStreamer->emitValue(MCSymbolRefExpr::create(Symbol, OutContext), 4);
  OutStreamer->emitIntValue(Init->getZExtValue(), Words * 2);
}

char TMS340AsmPrinter::ID = 0;

INITIALIZE_PASS(TMS340AsmPrinter, "tms340-asm-printer",
                "TMS340 Assembly Printer", false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeTMS340AsmPrinter() {
  RegisterAsmPrinter<TMS340AsmPrinter> X(getTheTMS340Target());
}

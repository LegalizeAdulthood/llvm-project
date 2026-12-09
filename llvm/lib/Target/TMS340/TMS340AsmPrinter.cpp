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
#include "llvm/Target/TargetLoweringObjectFile.h"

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
}

void TMS340AsmPrinter::emitInstruction(const MachineInstr *MI) {
  TMS340_MC::verifyInstructionPredicates(MI->getOpcode(),
                                         getSubtargetInfo().getFeatureBits());
  MCInst Inst;
  Inst.setOpcode(MI->getOpcode());
  for (const MachineOperand &MO : MI->explicit_operands()) {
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
  EmitToStreamer(*OutStreamer, Inst);
}

void TMS340AsmPrinter::emitGlobalVariable(const GlobalVariable *GV) {
  if (!GV->hasInitializer() || emitSpecialLLVMGlobal(GV))
    return;

  const auto *Init = dyn_cast<ConstantInt>(GV->getInitializer());
  if (!Init || !GV->getValueType()->isIntegerTy(32) || GV->isConstant() ||
      GV->hasSection() || GV->getAddressSpace() || GV->isThreadLocal() ||
      (!GV->hasExternalLinkage() && !GV->hasLocalLinkage()) ||
      getGVAlignment(GV, GV->getDataLayout()) != Align(4))
    reportFatalUsageError("TMS340 code generation requires writable, "
                          "32-bit aligned integer globals");

  MCSymbol *Symbol = getSymbol(GV);
  emitLinkage(GV, Symbol);
  if (OutStreamer->hasRawTextSupport()) {
    OutStreamer->emitRawText(Twine("\t.bss\t") + Symbol->getName() +
                             ", 32, 32");
  } else {
    OutStreamer->pushSection();
    OutStreamer->switchSection(getObjFileLowering().getBSSSection());
    OutStreamer->emitValueToAlignment(Align(4));
    OutStreamer->emitLabel(Symbol);
    OutStreamer->emitZeros(4);
    OutStreamer->popSection();
  }

  if (Init->isZero())
    return;

  // TI's ROM-model record contains a size in 16-bit words followed by
  // a 32-bit destination bit address and the initial value.
  OutStreamer->switchSection(OutContext.getELFSection(
      ".cinit", ELF::SHT_PROGBITS, ELF::SHF_ALLOC | ELF::SHF_WRITE));
  OutStreamer->emitInt16(2);
  OutStreamer->emitValue(MCSymbolRefExpr::create(Symbol, OutContext), 4);
  OutStreamer->emitInt32(Init->getZExtValue());
}

char TMS340AsmPrinter::ID = 0;

INITIALIZE_PASS(TMS340AsmPrinter, "tms340-asm-printer",
                "TMS340 Assembly Printer", false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeTMS340AsmPrinter() {
  RegisterAsmPrinter<TMS340AsmPrinter> X(getTheTMS340Target());
}

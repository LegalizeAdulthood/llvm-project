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
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/InitializePasses.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/ErrorHandling.h"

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
  void emitInstruction(const MachineInstr *MI) override;
};

} // namespace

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
    else
      reportFatalUsageError("unsupported TMS340 machine operand");
  }
  EmitToStreamer(*OutStreamer, Inst);
}

char TMS340AsmPrinter::ID = 0;

INITIALIZE_PASS(TMS340AsmPrinter, "tms340-asm-printer",
                "TMS340 Assembly Printer", false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void
LLVMInitializeTMS340AsmPrinter() {
  RegisterAsmPrinter<TMS340AsmPrinter> X(getTheTMS340Target());
}

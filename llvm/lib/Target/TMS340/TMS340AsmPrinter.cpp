//===-- TMS340CodeGen.cpp - TMS34010 leaf code generation
//------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TMS340.h"
#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TMS340Debug.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/ADT/STLFunctionalExtras.h"
#include "llvm/ADT/SmallPtrSet.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/AsmPrinterHandler.h"
#include "llvm/CodeGen/MachineInstr.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/Instruction.h"
#include "llvm/IR/Module.h"
#include "llvm/InitializePasses.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstBuilder.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/MCSymbol.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Target/TargetLoweringObjectFile.h"
#include "llvm/Target/TargetMachine.h"
#include <algorithm>

using namespace llvm;

namespace {
class TMS340AsmPrinter : public AsmPrinter {
public:
  static char ID;
  TMS340AsmPrinter(TargetMachine &TM, std::unique_ptr<MCStreamer> Streamer);

  StringRef getPassName() const override { return "TMS340 Assembly Printer"; }
  void emitStartOfAsmFile(Module &M) override;
  void emitInstruction(const MachineInstr *MI) override;
  void emitCopyBlock128(const MachineInstr &MI);
  bool PrintAsmOperand(const MachineInstr *MI, unsigned OpNo,
                       const char *ExtraCode, raw_ostream &OS) override;
  void emitGlobalVariable(const GlobalVariable *GV) override;
  void emitXXStructorList(const DataLayout &DL, const Constant *List,
                          bool IsCtor) override;

private:
  SmallPtrSet<MCSymbol *, 8> DeclaredLibcalls;
  const MCExpr *lowerNativeAddress(const Constant &Value);
  void emitInitializerHeader(MCSymbol *Symbol, uint64_t Offset, uint64_t Bytes);
  void emitPackedInitializer(const Constant &Init, MCSymbol *Symbol);
  void visitInitializerFields(
      const Constant &Init,
      function_ref<void(uint64_t, uint32_t, const MCExpr *)> EmitField);
};

} // namespace

TMS340AsmPrinter::TMS340AsmPrinter(TargetMachine &TM,
                                   std::unique_ptr<MCStreamer> Streamer)
    : AsmPrinter(TM, std::move(Streamer), ID) {
  if (TM.getMCSubtargetInfo().hasFeature(TMS340::FeatureTICOFF))
    addAsmPrinterHandler(createTMS340DebugHandler(*this));
}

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

bool TMS340AsmPrinter::PrintAsmOperand(const MachineInstr *MI, unsigned OpNo,
                                       const char *ExtraCode, raw_ostream &OS) {
  const MachineOperand &Op = MI->getOperand(OpNo);
  if (!ExtraCode && Op.isReg()) {
    OS << OutContext.getRegisterInfo()->getName(Op.getReg());
    return false;
  }
  if (!ExtraCode && (Op.isImm() || Op.isGlobal()))
    ExtraCode = "c";
  return AsmPrinter::PrintAsmOperand(MI, OpNo, ExtraCode, OS);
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

static unsigned getCompareOpcode(const MachineInstr &MI) {
  switch (MI.getOpcode()) {
  case TMS340::CmpRegBranch:
    return TMS340::CMPrr;
  case TMS340::CmpWordBranch: {
    const int64_t Value = MI.getOperand(3).getImm();
    return MI.getMF()->getSubtarget().hasFeature(TMS340::FeatureTMS34020) &&
                   Value >= 1 && Value <= 32
               ? TMS340::CMPK
               : TMS340::CMPIW;
  }
  case TMS340::CmpLongBranch:
    return TMS340::CMPIL;
  default:
    return 0;
  }
}

void TMS340AsmPrinter::emitCopyBlock128(const MachineInstr &MI) {
  EmitToStreamer(*OutStreamer, MCInstBuilder(TMS340::MOVErr)
                                   .addReg(TMS340::B0)
                                   .addReg(MI.getOperand(0).getReg()));
  EmitToStreamer(*OutStreamer, MCInstBuilder(TMS340::MOVErr)
                                   .addReg(TMS340::B2)
                                   .addReg(MI.getOperand(1).getReg()));
  EmitToStreamer(*OutStreamer,
                 MCInstBuilder(TMS340::MOVIW).addReg(TMS340::B7).addImm(1024));
  EmitToStreamer(*OutStreamer,
                 MCInstBuilder(TMS340::BLMOVE).addImm(0).addImm(0));
}

void TMS340AsmPrinter::emitInstruction(const MachineInstr *MI) {
  TMS340_MC::verifyInstructionPredicates(MI->getOpcode(),
                                         getSubtargetInfo().getFeatureBits());
  if (MI->getOpcode() == TMS340::CopyBlock128) {
    emitCopyBlock128(*MI);
    return;
  }
  unsigned Opcode = getFieldMoveOpcode(MI->getOpcode());
  bool UsesField0 = Opcode != MI->getOpcode();
  unsigned NumOperands = MI->getNumExplicitOperands();
  if (unsigned Compare = getCompareOpcode(*MI)) {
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
    if (MO.isReg()) {
      Inst.addOperand(MCOperand::createReg(MO.getReg()));
    } else if (MO.isImm()) {
      Inst.addOperand(MCOperand::createImm(MO.getImm()));
    } else if (MO.isMBB()) {
      Inst.addOperand(MCOperand::createExpr(
          MCSymbolRefExpr::create(MO.getMBB()->getSymbol(), OutContext)));
    } else if (MO.isGlobal()) {
      const MCExpr *Expr =
          MCSymbolRefExpr::create(getSymbol(MO.getGlobal()), OutContext);
      if (MO.getOffset())
        Expr = MCBinaryExpr::createAdd(
            Expr, MCConstantExpr::create(MO.getOffset(), OutContext),
            OutContext);
      Inst.addOperand(MCOperand::createExpr(Expr));
    } else if (MO.isSymbol()) {
      MCSymbol *Symbol = GetExternalSymbolSymbol(MO.getSymbolName());
      if (DeclaredLibcalls.insert(Symbol).second)
        OutStreamer->emitSymbolAttribute(Symbol, MCSA_Global);
      Inst.addOperand(
          MCOperand::createExpr(MCSymbolRefExpr::create(Symbol, OutContext)));
    } else if (!MO.isRegMask()) {
      reportFatalUsageError("unsupported TMS340 machine operand");
    }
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

void TMS340AsmPrinter::emitInitializerHeader(MCSymbol *Symbol, uint64_t Offset,
                                             uint64_t Bytes) {
  OutStreamer->emitInt16(divideCeil(Bytes, 2));
  const MCExpr *Dest = MCSymbolRefExpr::create(Symbol, OutContext);
  if (Offset)
    Dest = MCBinaryExpr::createAdd(
        Dest, MCConstantExpr::create(Offset * 8, OutContext), OutContext);
  OutStreamer->emitValue(Dest, 4);
}

void TMS340AsmPrinter::visitInitializerFields(
    const Constant &Init,
    function_ref<void(uint64_t, uint32_t, const MCExpr *)> EmitField) {
  const DataLayout &DL = getDataLayout();
  Type *Ty = Init.getType();
  uint64_t Size = DL.getTypeAllocSize(Ty);
  if (Init.isNullValue() || isa<UndefValue>(Init)) {
    EmitField(Size, 0, nullptr);
    return;
  }
  if (auto *Record = dyn_cast<StructType>(Ty)) {
    const StructLayout *Layout = DL.getStructLayout(Record);
    uint64_t End = 0;
    for (unsigned I = 0; I < Record->getNumElements(); ++I) {
      uint64_t Offset = Layout->getElementOffset(I);
      EmitField(Offset - End, 0, nullptr);
      visitInitializerFields(*Init.getAggregateElement(I), EmitField);
      End = Offset + DL.getTypeAllocSize(Record->getElementType(I));
    }
    EmitField(Size - End, 0, nullptr);
    return;
  }
  if (auto *Array = dyn_cast<ArrayType>(Ty)) {
    for (unsigned I = 0; I < Array->getNumElements(); ++I)
      visitInitializerFields(*Init.getAggregateElement(I), EmitField);
    return;
  }
  if (const auto *Int = dyn_cast<ConstantInt>(&Init);
      Int && (Size == 1 || Size == 2 || Size == 4)) {
    EmitField(Size, Int->getZExtValue(), nullptr);
    return;
  }
  if (Size == 4)
    if (const MCExpr *Address = lowerNativeAddress(Init)) {
      EmitField(Size, 0, Address);
      return;
    }
  reportFatalUsageError("unsupported TMS340 record initializer field");
}

void TMS340AsmPrinter::emitPackedInitializer(const Constant &Init,
                                             MCSymbol *Symbol) {
  struct Field {
    uint64_t Bytes;
    uint32_t Value;
    const MCExpr *Address;
  };

  SmallVector<Field, 16> Fields;
  uint64_t Bytes = 0;
  uint64_t Offset = 0;
  auto Emit = [&](const Field &F) {
    if (!OutStreamer->hasRawTextSupport()) {
      if (F.Address)
        OutStreamer->emitValue(F.Address, F.Bytes);
      else if (F.Value)
        OutStreamer->emitIntValue(F.Value, F.Bytes);
      else
        OutStreamer->emitZeros(F.Bytes);
      return;
    }

    std::string Text;
    raw_string_ostream OS(Text);
    if (F.Address || F.Value) {
      OS << "\t.field\t";
      if (F.Address)
        OutContext.getAsmInfo().printExpr(OS, *F.Address);
      else
        OS << F.Value;
      OS << ", " << F.Bytes * 8;
    } else {
      OS << "\t.space\t" << F.Bytes * 8;
    }
    OutStreamer->emitRawText(OS.str());
  };

  auto Flush = [&] {
    if (!Bytes)
      return;
    emitInitializerHeader(Symbol, Offset, Bytes);
    for (const Field &F : Fields)
      Emit(F);
    // The loader copies complete words. If this chunk ends on an odd byte,
    // the next chunk starts at that byte and overwrites the padding.
    if (Bytes % 2)
      Emit({1, 0, nullptr});
    Offset += Bytes;
    Bytes = 0;
    Fields.clear();
  };

  constexpr uint64_t MaxBytes = UINT16_MAX * 2;
  visitInitializerFields(
      Init, [&](uint64_t Size, uint32_t Value, const MCExpr *Address) {
        if (Size > MaxBytes - Bytes)
          Flush();
        while (Size > MaxBytes) {
          Fields.push_back({MaxBytes, 0, nullptr});
          Bytes = MaxBytes;
          Flush();
          Size -= MaxBytes;
        }
        if (Size) {
          Fields.push_back({Size, Value, Address});
          Bytes += Size;
        }
      });
  Flush();
}

void TMS340AsmPrinter::emitXXStructorList(const DataLayout &DL,
                                          const Constant *List, bool IsCtor) {
  SmallVector<Structor, 8> Structors;
  preprocessXXStructorList(DL, List, Structors);
  if (Structors.empty())
    return;
  if (!IsCtor) {
    List->getContext().emitError(
        "TMS340 static destructors require __cxa_atexit");
    return;
  }
  for (const Structor &S : Structors) {
    if (!isa<GlobalValue>(S.Func)) {
      List->getContext().emitError(
          "TMS340 constructor table requires a direct function address");
      return;
    }
    if (S.Priority != 65535 || S.ComdatKey) {
      List->getContext().emitError(
          "TMS340 supports only default-priority constructors without COMDAT");
      return;
    }
  }

  OutStreamer->switchSection(
      OutContext.getELFSection(".pinit", ELF::SHT_PROGBITS, ELF::SHF_ALLOC));
  if (OutStreamer->hasRawTextSupport())
    OutStreamer->emitRawText("\t.even");
  else
    emitAlignment(Align(2));
  for (const Structor &S : Structors)
    OutStreamer->emitValue(
        MCSymbolRefExpr::create(getSymbol(cast<GlobalValue>(S.Func)),
                                OutContext),
        4);
}

void TMS340AsmPrinter::emitGlobalVariable(const GlobalVariable *GV) {
  if (!GV->hasInitializer() || emitSpecialLLVMGlobal(GV))
    return;

  const Constant *Init = GV->getInitializer();
  auto *Array = dyn_cast<ArrayType>(Init->getType());
  Type *Elem = Array ? Array->getElementType() : Init->getType();
  unsigned Bits = Elem->isIntegerTy() ? Elem->getIntegerBitWidth() : 0;
  // Optimized static guards can be i1 globals, with byte-sized storage.
  if (Bits == 1)
    Bits = 8;
  const bool IsInteger = Bits == 8 || Bits == 16 || Bits == 32;
  if (!IsInteger && !Elem->isAggregateType())
    reportFatalUsageError("unsupported TMS340 global element type");
  uint64_t Size = getDataLayout().getTypeAllocSize(Init->getType());
  if (Size > UINT32_MAX / 8)
    reportFatalUsageError("TMS340 global exceeds the native address range");
  Align Requested = getGVAlignment(GV, GV->getDataLayout());
  if (GV->hasSection() || GV->getAddressSpace() || GV->isThreadLocal() ||
      (!GV->hasExternalLinkage() && !GV->hasLocalLinkage()) ||
      Requested > Align(4))
    reportFatalUsageError("unsupported TMS340 global attributes");

  Align Alignment = std::max(Requested, Size >= 4 ? Align(4) : Align(2));

  MCSymbol *Symbol = getSymbol(GV);
  emitLinkage(GV, Symbol);
  if (OutStreamer->hasRawTextSupport()) {
    OutStreamer->emitRawText(Twine("\t.bss\t") + Symbol->getName() + ", " +
                             Twine(Size * 8) + ", " +
                             Twine(Alignment.value() * 8));
  } else {
    OutStreamer->pushSection();
    OutStreamer->switchSection(getObjFileLowering().getBSSSection());
    OutStreamer->emitValueToAlignment(Alignment);
    OutStreamer->emitLabel(Symbol);
    OutStreamer->emitZeros(Size);
    OutStreamer->popSection();
  }

  if (Init->isNullValue() || !Size)
    return;

  // TI's ROM-model record contains a size in 16-bit words followed by
  // a 32-bit destination bit address and the initial value.
  OutStreamer->switchSection(OutContext.getELFSection(
      ".cinit", ELF::SHT_PROGBITS, ELF::SHF_ALLOC | ELF::SHF_WRITE));
  if (!IsInteger) {
    emitPackedInitializer(*Init, Symbol);
    return;
  }

  uint64_t Count = Array ? Array->getNumElements() : 1;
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
    emitInitializerHeader(Symbol, uint64_t(Start) * Bits / 8,
                          Length * Bits / 8);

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

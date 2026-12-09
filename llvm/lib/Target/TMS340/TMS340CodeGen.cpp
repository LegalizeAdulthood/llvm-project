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
#include "llvm/CodeGen/CodeGenTargetMachineImpl.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/SelectionDAGISel.h"
#include "llvm/CodeGen/SelectionDAGNodes.h"
#include "llvm/CodeGen/SelectionDAGTargetInfo.h"
#include "llvm/CodeGen/TargetFrameLowering.h"
#include "llvm/CodeGen/TargetInstrInfo.h"
#include "llvm/CodeGen/TargetLowering.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/TargetPassConfig.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/InitializePasses.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"

#define GET_INSTRINFO_HEADER
#include "TMS340GenInstrInfo.inc"
#define GET_REGINFO_HEADER
#include "TMS340GenRegisterInfo.inc"
#define GET_SUBTARGETINFO_HEADER
#include "TMS340GenSubtargetInfo.inc"

using namespace llvm;

#define DEBUG_TYPE "tms340-isel"

namespace llvm {
void initializeTMS340ISelLegacyPass(PassRegistry &);
void initializeTMS340AsmPrinterPass(PassRegistry &);

namespace TMS340ISD {
enum NodeType : unsigned { RET = ISD::BUILTIN_OP_END };
}
class TMS340FrameLowering : public TargetFrameLowering {
public:
  TMS340FrameLowering() : TargetFrameLowering(StackGrowsUp, Align(4), 0) {}

  void emitPrologue(MachineFunction &MF, MachineBasicBlock &) const override;
  void emitEpilogue(MachineFunction &, MachineBasicBlock &) const override {}
  bool hasFPImpl(const MachineFunction &) const override { return false; }
};

} // namespace llvm

namespace {

class TMS340RegisterInfo : public TMS340GenRegisterInfo {
public:
  TMS340RegisterInfo();
  const MCPhysReg *getCalleeSavedRegs(const MachineFunction *) const override;
  BitVector getReservedRegs(const MachineFunction &) const override;
  bool eliminateFrameIndex(MachineBasicBlock::iterator, int, unsigned,
                           RegScavenger *) const override;
  Register getFrameRegister(const MachineFunction &) const override {
    return TMS340::A13;
  }
};

class TMS340InstrInfo : public TMS340GenInstrInfo {
public:
  TMS340InstrInfo(const TargetSubtargetInfo &STI, const TMS340RegisterInfo &RI)
      : TMS340GenInstrInfo(STI, RI) {}
  void copyPhysReg(MachineBasicBlock &MBB, MachineBasicBlock::iterator Where,
                   const DebugLoc &DL, Register Dst, Register Src, bool KillSrc,
                   bool RenamableDst = false,
                   bool RenamableSrc = false) const override;
};

class TMS340TargetLowering : public TargetLowering {
public:
  TMS340TargetLowering(const TargetMachine &TM, const TargetSubtargetInfo &STI);

  SDValue LowerFormalArguments(SDValue Chain, CallingConv::ID CC, bool IsVarArg,
                               const SmallVectorImpl<ISD::InputArg> &Ins,
                               const SDLoc &, SelectionDAG &DAG,
                               SmallVectorImpl<SDValue> &) const override;
  SDValue LowerReturn(SDValue Chain, CallingConv::ID CC, bool IsVarArg,
                      const SmallVectorImpl<ISD::OutputArg> &Outs,
                      const SmallVectorImpl<SDValue> &OutVals, const SDLoc &DL,
                      SelectionDAG &DAG) const override;
  SDValue LowerCall(CallLoweringInfo &,
                    SmallVectorImpl<SDValue> &) const override;
  const char *getTargetNodeName(unsigned Opcode) const override;
};

class TMS340Subtarget : public TMS340GenSubtargetInfo {
  TMS340RegisterInfo RegInfo;
  TMS340InstrInfo InstrInfo;
  TMS340FrameLowering FrameLowering;
  SelectionDAGTargetInfo SDInfo;
  TMS340TargetLowering TLInfo;

public:
  TMS340Subtarget(const Triple &TT, StringRef CPU, StringRef FS,
                  const TargetMachine &TM)
      : TMS340GenSubtargetInfo(TT, CPU, CPU, FS), InstrInfo(*this, RegInfo),
        TLInfo(TM, *this) {}

  const TMS340InstrInfo *getInstrInfo() const override { return &InstrInfo; }
  const TMS340RegisterInfo *getRegisterInfo() const override {
    return &RegInfo;
  }
  const TMS340FrameLowering *getFrameLowering() const override {
    return &FrameLowering;
  }
  const SelectionDAGTargetInfo *getSelectionDAGInfo() const override {
    return &SDInfo;
  }
  const TMS340TargetLowering *getTargetLowering() const override {
    return &TLInfo;
  }
};

class TMS340TargetMachine : public CodeGenTargetMachineImpl {
  std::unique_ptr<TargetLoweringObjectFile> ObjectFile;
  TMS340Subtarget Subtarget;

public:
  TMS340TargetMachine(const Target &T, const Triple &TT, StringRef CPU,
                      StringRef FS, const TargetOptions &Options,
                      std::optional<Reloc::Model> RM,
                      std::optional<CodeModel::Model> CM, CodeGenOptLevel OL,
                      bool JIT);
  ~TMS340TargetMachine() override;

  const TMS340Subtarget *getSubtargetImpl(const Function &F) const override;
  TargetLoweringObjectFile *getObjFileLowering() const override {
    return ObjectFile.get();
  }
  TargetPassConfig *createPassConfig(PassManagerBase &PM) override;
};

class TMS340ISel : public SelectionDAGISel {
public:
  TMS340ISel(TMS340TargetMachine &TM, CodeGenOptLevel OL)
      : SelectionDAGISel(TM, OL) {}
  void Select(SDNode *Node) override;

private:
  bool selectAbsoluteGlobal(SDValue Address, SDValue &Symbol);
#include "TMS340GenDAGISel.inc"
};

class TMS340ISelLegacy : public SelectionDAGISelLegacy {
public:
  static char ID;
  TMS340ISelLegacy(TMS340TargetMachine &TM, CodeGenOptLevel OL)
      : SelectionDAGISelLegacy(ID, std::make_unique<TMS340ISel>(TM, OL)) {}
};

class TMS340PassConfig : public TargetPassConfig {
public:
  TMS340PassConfig(TMS340TargetMachine &TM, PassManagerBase &PM)
      : TargetPassConfig(TM, PM) {}
  bool addInstSelector() override;
};

} // namespace

#define GET_INSTRINFO_CTOR_DTOR
#include "TMS340GenInstrInfo.inc"
#define GET_REGINFO_TARGET_DESC
#include "TMS340GenRegisterInfo.inc"
#define GET_SUBTARGETINFO_CTOR
#include "TMS340GenSubtargetInfo.inc"

TMS340RegisterInfo::TMS340RegisterInfo() : TMS340GenRegisterInfo(0) {}

const MCPhysReg *
TMS340RegisterInfo::getCalleeSavedRegs(const MachineFunction *) const {
  return CSR_TMS340_SaveList;
}

BitVector TMS340RegisterInfo::getReservedRegs(const MachineFunction &) const {
  BitVector Reserved(getNumRegs());
  markSuperRegs(Reserved, TMS340::SP);
  markSuperRegs(Reserved, TMS340::B15);
  markSuperRegs(Reserved, TMS340::A13);
  markSuperRegs(Reserved, TMS340::A14);
  return Reserved;
}

bool TMS340RegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator, int,
                                             unsigned, RegScavenger *) const {
  reportFatalUsageError(
      "TMS340 code generation does not yet support stack slots");
}

void TMS340InstrInfo::copyPhysReg(MachineBasicBlock &MBB,
                                  MachineBasicBlock::iterator Where,
                                  const DebugLoc &DL, Register Dst,
                                  Register Src, bool KillSrc, bool RenamableDst,
                                  bool RenamableSrc) const {
  BuildMI(MBB, Where, DL, get(TMS340::MOVErr))
      .addReg(Dst, RegState::Define | getRenamableRegState(RenamableDst))
      .addReg(Src,
              getKillRegState(KillSrc) | getRenamableRegState(RenamableSrc));
}

void TMS340FrameLowering::emitPrologue(MachineFunction &MF,
                                       MachineBasicBlock &) const {
  if (MF.getFrameInfo().getStackSize())
    reportFatalUsageError(
        "TMS340 code generation does not yet support stack frames");
}

TMS340TargetLowering::TMS340TargetLowering(const TargetMachine &TM,
                                           const TargetSubtargetInfo &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i32, &TMS340::GR32RegClass);
  computeRegisterProperties(STI.getRegisterInfo());
  setMinFunctionAlignment(Align(2));
}

SDValue TMS340TargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CC, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &, SelectionDAG &,
    SmallVectorImpl<SDValue> &) const {
  if (CC != CallingConv::C || IsVarArg || !Ins.empty())
    reportFatalUsageError(
        "TMS340 code generation supports only C functions without arguments");
  return Chain;
}

SDValue
TMS340TargetLowering::LowerReturn(SDValue Chain, CallingConv::ID, bool,
                                  const SmallVectorImpl<ISD::OutputArg> &Outs,
                                  const SmallVectorImpl<SDValue> &OutVals,
                                  const SDLoc &DL, SelectionDAG &DAG) const {
  SDValue Cleanup = DAG.getTargetConstant(0, DL, MVT::i32);
  if (Outs.empty())
    return DAG.getNode(TMS340ISD::RET, DL, MVT::Other, Chain, Cleanup);
  if (Outs.size() != 1 || Outs.front().VT != MVT::i32 ||
      Outs.front().ArgVT != MVT::i32)
    reportFatalUsageError(
        "TMS340 code generation supports only 32-bit scalar and void returns");

  Chain = DAG.getCopyToReg(Chain, DL, TMS340::A8, OutVals.front(), SDValue());
  return DAG.getNode(TMS340ISD::RET, DL, MVT::Other, Chain, Cleanup,
                     DAG.getRegister(TMS340::A8, MVT::i32), Chain.getValue(1));
}

SDValue TMS340TargetLowering::LowerCall(CallLoweringInfo &,
                                        SmallVectorImpl<SDValue> &) const {
  reportFatalUsageError("TMS340 code generation does not yet support calls");
}

const char *TMS340TargetLowering::getTargetNodeName(unsigned Opcode) const {
  return Opcode == TMS340ISD::RET ? "TMS340ISD::RET" : nullptr;
}

static StringRef getSupportedCPU(StringRef CPU) {
  if (CPU.empty())
    return "tms34010";
  if (CPU == "tms34010" || CPU == "tms34020")
    return CPU;
  reportFatalUsageError(Twine("unsupported TMS340 code generation CPU '") +
                        CPU + "'");
}

static StringRef getSupportedFeatures(StringRef CPU, StringRef FS) {
  SmallVector<StringRef, 4> Features;
  FS.split(Features, ',', -1, false);
  for (StringRef Feature : Features) {
    if (Feature == "+ti-coff" ||
        Feature == (CPU == "tms34020" ? "+tms34020" : "-tms34020"))
      continue;
    reportFatalUsageError(
        Twine("unsupported TMS340 code generation feature '") + Feature +
        "' for CPU '" + CPU + "'");
  }
  return FS;
}

TMS340TargetMachine::TMS340TargetMachine(const Target &T, const Triple &TT,
                                         StringRef CPU, StringRef FS,
                                         const TargetOptions &Options,
                                         std::optional<Reloc::Model> RM,
                                         std::optional<CodeModel::Model> CM,
                                         CodeGenOptLevel OL, bool)
    : CodeGenTargetMachineImpl(T, TT, getSupportedCPU(CPU), FS, Options,
                               RM.value_or(Reloc::Static),
                               getEffectiveCodeModel(CM, CodeModel::Small), OL),
      ObjectFile(std::make_unique<TargetLoweringObjectFileELF>()),
      Subtarget(TT, getTargetCPU(), getSupportedFeatures(getTargetCPU(), FS),
                *this) {
  if (getRelocationModel() != Reloc::Static)
    reportFatalUsageError("TMS340 code generation requires static relocation");
  initAsmInfo();
}

TMS340TargetMachine::~TMS340TargetMachine() = default;

const TMS340Subtarget *
TMS340TargetMachine::getSubtargetImpl(const Function &F) const {
  StringRef CPU = F.getFnAttribute("target-cpu").getValueAsString();
  if (!CPU.empty() && getSupportedCPU(CPU) != getTargetCPU())
    reportFatalUsageError(Twine("TMS340 function '") + F.getName() +
                          "' uses CPU '" + CPU + "' but the output uses CPU '" +
                          getTargetCPU() + "'");
  getSupportedFeatures(getTargetCPU(),
                       F.getFnAttribute("target-features").getValueAsString());
  return &Subtarget;
}

TargetPassConfig *TMS340TargetMachine::createPassConfig(PassManagerBase &PM) {
  return new TMS340PassConfig(*this, PM);
}

bool TMS340PassConfig::addInstSelector() {
  addPass(new TMS340ISelLegacy(getTM<TMS340TargetMachine>(), getOptLevel()));
  return false;
}

bool TMS340ISel::selectAbsoluteGlobal(SDValue Address, SDValue &Symbol) {
  const auto *Global = dyn_cast<GlobalAddressSDNode>(Address);
  if (!Global || Global->getOffset() || Global->getAddressSpace() ||
      !isa<GlobalVariable>(Global->getGlobal()))
    return false;

  // This address is the symbol's native bit address. No LLVM byte addend
  // is carried to the relocation.
  Symbol = CurDAG->getTargetGlobalAddress(Global->getGlobal(), SDLoc(Address),
                                          MVT::i32);
  return true;
}

void TMS340ISel::Select(SDNode *Node) {
  if (Node->isMachineOpcode()) {
    Node->setNodeId(-1);
    return;
  }
  if (auto *Const = dyn_cast<ConstantSDNode>(Node);
      Const && Node->getOpcode() == ISD::Constant &&
      Node->getValueType(0) == MVT::i32) {
    int64_t Value = Const->getSExtValue();
    unsigned Opc = TMS340::MOVIL;
    if (Value >= 1 && Value <= 32)
      Opc = TMS340::MOVK;
    else if (isInt<16>(Value))
      Opc = TMS340::MOVIW;
    SDValue Imm = CurDAG->getTargetConstant(Const->getAPIntValue(), SDLoc(Node),
                                            MVT::i32);
    CurDAG->SelectNodeTo(Node, Opc, MVT::i32, Imm);
    return;
  }
  SelectCode(Node);
}

char TMS340ISelLegacy::ID = 0;

INITIALIZE_PASS(TMS340ISelLegacy, DEBUG_TYPE,
                "TMS340 DAG instruction selection", false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340Target() {
  RegisterTargetMachine<TMS340TargetMachine> X(getTheTMS340Target());
  PassRegistry &PR = *PassRegistry::getPassRegistry();
  initializeTMS340ISelLegacyPass(PR);
  initializeTMS340AsmPrinterPass(PR);
}

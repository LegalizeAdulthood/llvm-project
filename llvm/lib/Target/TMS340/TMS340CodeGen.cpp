//===-- TMS340CodeGen.cpp - TMS340 code generation ------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TMS340.h"
#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TMS340FrameLowering.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/FloatingPointMode.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/CodeGen/CodeGenTargetMachineImpl.h"
#include "llvm/CodeGen/LivePhysRegs.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineFunctionPass.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/RegisterScavenging.h"
#include "llvm/CodeGen/SelectionDAGISel.h"
#include "llvm/CodeGen/SelectionDAGNodes.h"
#include "llvm/CodeGen/SelectionDAGTargetInfo.h"
#include "llvm/CodeGen/TargetInstrInfo.h"
#include "llvm/CodeGen/TargetLowering.h"
#include "llvm/CodeGen/TargetLoweringObjectFileImpl.h"
#include "llvm/CodeGen/TargetPassConfig.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/InlineAsm.h"
#include "llvm/IR/InstIterator.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicsTMS340.h"
#include "llvm/IR/Module.h"
#include "llvm/InitializePasses.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Pass.h"
#include "llvm/Support/CommandLine.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Transforms/Utils/BasicBlockUtils.h"
#include <iterator>

#define GET_INSTRINFO_HEADER
#include "TMS340GenInstrInfo.inc"
#define GET_REGINFO_HEADER
#include "TMS340GenRegisterInfo.inc"
#define GET_SUBTARGETINFO_HEADER
#include "TMS340GenSubtargetInfo.inc"

using namespace llvm;

#define DEBUG_TYPE "tms340-isel"

static cl::opt<bool>
    InlineTMS34082Add("tms34082-inline-add", cl::Hidden, cl::init(true),
                      cl::desc("Lower guarded TMS34082 float adds directly"));

namespace {

namespace TMS340ISD {
enum NodeType : unsigned {
  RET = ISD::BUILTIN_OP_END,
  RETI,
  CALL,
  CALL_WIDE,
  SAVE_PROGRAM_SP,
  PUSH_ARGUMENT,
  RESERVE_RESULT,
  POP_RESULT,
  BR_CC,
  SELECT_CC,
};
} // namespace TMS340ISD

// These conditions occupy adjacent inverse pairs in the jump opcode.
enum JumpCondition : unsigned {
  JumpAlways = 0,
  JumpLS = 2,
  JumpHI,
  JumpLT,
  JumpGE,
  JumpLE,
  JumpGT,
  JumpLO,
  JumpHS,
  JumpEQ,
  JumpNE
};

struct TMS340MachineFunctionInfo : MachineFunctionInfo {
  int VarArgsFrameIndex = 0;

  TMS340MachineFunctionInfo(const Function &, const TargetSubtargetInfo *) {}
};

class TMS340RegisterInfo : public TMS340GenRegisterInfo {
public:
  TMS340RegisterInfo();
  const MCPhysReg *getCalleeSavedRegs(const MachineFunction *) const override;
  const uint32_t *getCallPreservedMask(const MachineFunction &,
                                       CallingConv::ID) const override;
  BitVector getReservedRegs(const MachineFunction &) const override;
  bool isAsmClobberable(const MachineFunction &MF,
                        MCRegister PhysReg) const override;
  bool requiresRegisterScavenging(const MachineFunction &) const override {
    return true;
  }
  bool eliminateFrameIndex(MachineBasicBlock::iterator, int, unsigned,
                           RegScavenger *) const override;
  Register getFrameRegister(const MachineFunction &) const override {
    return TMS340::A13;
  }
};

class TMS340InstrInfo : public TMS340GenInstrInfo {
public:
  TMS340InstrInfo(const TargetSubtargetInfo &STI, const TMS340RegisterInfo &RI)
      : TMS340GenInstrInfo(STI, RI, TMS340::CallSeqStart, TMS340::CallSeqEnd) {}
  void copyPhysReg(MachineBasicBlock &MBB, MachineBasicBlock::iterator Where,
                   const DebugLoc &DL, Register Dst, Register Src, bool KillSrc,
                   bool RenamableDst = false,
                   bool RenamableSrc = false) const override;

  void storeRegToStackSlot(MachineBasicBlock &MBB,
                           MachineBasicBlock::iterator Where, Register Src,
                           bool Kill, int FI, const TargetRegisterClass *,
                           Register VReg,
                           MachineInstr::MIFlag Flags) const override;
  void loadRegFromStackSlot(MachineBasicBlock &MBB,
                            MachineBasicBlock::iterator Where, Register Dst,
                            int FI, const TargetRegisterClass *, Register VReg,
                            unsigned SubReg,
                            MachineInstr::MIFlag Flags) const override;
  bool expandPostRAPseudo(MachineInstr &MI) const override;
  void expandPixelBlock(MachineInstr &MI, unsigned Opcode,
                        ArrayRef<MCPhysReg> Inputs) const;
  bool analyzeBranch(MachineBasicBlock &MBB, MachineBasicBlock *&TBB,
                     MachineBasicBlock *&FBB,
                     SmallVectorImpl<MachineOperand> &Cond,
                     bool AllowModify) const override;
  unsigned insertBranch(MachineBasicBlock &MBB, MachineBasicBlock *TBB,
                        MachineBasicBlock *FBB, ArrayRef<MachineOperand> Cond,
                        const DebugLoc &DL, int *BytesAdded) const override;
  unsigned removeBranch(MachineBasicBlock &MBB,
                        int *BytesRemoved) const override;
  bool
  reverseBranchCondition(SmallVectorImpl<MachineOperand> &Cond) const override;
  unsigned getInstSizeInBytes(const MachineInstr &MI) const override;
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
  SDValue LowerOperation(SDValue Op, SelectionDAG &DAG) const override;
  SDValue PerformDAGCombine(SDNode *N, DAGCombinerInfo &DCI) const override;
  bool isOffsetFoldingLegal(const GlobalAddressSDNode *GA) const override;
  std::pair<unsigned, const TargetRegisterClass *>
  getRegForInlineAsmConstraint(const TargetRegisterInfo *TRI,
                               StringRef Constraint, MVT VT) const override;
  ConstraintType getConstraintType(StringRef Constraint) const override;
  void LowerAsmOperandForConstraint(SDValue Op, StringRef Constraint,
                                    std::vector<SDValue> &Ops,
                                    SelectionDAG &DAG) const override;
  bool allowsMisalignedMemoryAccesses(EVT VT, unsigned AddrSpace, Align,
                                      MachineMemOperand::Flags Flags,
                                      unsigned *Fast) const override;
  EVT getSetCCResultType(const DataLayout &, LLVMContext &,
                         EVT VT) const override;
  bool shouldPreservePtrArith(const Function &, EVT PtrVT) const override {
    return PtrVT == MVT::i32;
  }
  MachineBasicBlock *
  EmitInstrWithCustomInserter(MachineInstr &MI,
                              MachineBasicBlock *MBB) const override;
};

class TMS340SelectionDAGInfo : public SelectionDAGTargetInfo {
public:
  bool shouldPreferTargetMemcpy(const SelectionDAG &DAG, uint64_t Size,
                                Align DstAlign, Align SrcAlign, bool IsVolatile,
                                unsigned DstAS, unsigned SrcAS) const override;
  SDValue EmitTargetCodeForMemcpy(SelectionDAG &DAG, const SDLoc &DL,
                                  SDValue Chain, SDValue Dst, SDValue Src,
                                  SDValue Size, Align DstAlign, Align SrcAlign,
                                  bool IsVolatile, bool AlwaysInline,
                                  bool &IsTailCall,
                                  MachinePointerInfo DstPtrInfo,
                                  MachinePointerInfo SrcPtrInfo) const override;
};

class TMS340Subtarget : public TMS340GenSubtargetInfo {
  TMS340RegisterInfo RegInfo;
  TMS340InstrInfo InstrInfo;
  TMS340FrameLowering FrameLowering;
  TMS340SelectionDAGInfo SDInfo;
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
  MachineFunctionInfo *
  createMachineFunctionInfo(BumpPtrAllocator &Allocator, const Function &F,
                            const TargetSubtargetInfo *STI) const override;
  TargetPassConfig *createPassConfig(PassManagerBase &PM) override;
};

class TMS340ISel : public SelectionDAGISel {
public:
  TMS340ISel(TMS340TargetMachine &TM, CodeGenOptLevel OL)
      : SelectionDAGISel(TM, OL) {}
  void Select(SDNode *Node) override;

private:
  bool selectAbsoluteGlobal(SDValue Address, SDValue &Symbol);
  bool selectFrameSlot(SDValue Address, SDValue &Base);
  bool selectNativeOffset(SDValue Address, SDValue &Base, SDValue &Offset);
#include "TMS340GenDAGISel.inc"
};

class TMS340ISelLegacy : public SelectionDAGISelLegacy {
public:
  static char ID;
  TMS340ISelLegacy(TMS340TargetMachine &TM, CodeGenOptLevel OL)
      : SelectionDAGISelLegacy(ID, std::make_unique<TMS340ISel>(TM, OL)) {}
};

class TMS340CountedBranch : public MachineFunctionPass {
public:
  static char ID;
  TMS340CountedBranch() : MachineFunctionPass(ID) {}

protected:
  bool runOnMachineFunction(MachineFunction &MF) override;
};

class TMS340InlineAdd : public FunctionPass {
  const TMS340TargetMachine &TM;

public:
  static char ID;
  explicit TMS340InlineAdd(const TMS340TargetMachine &TM)
      : FunctionPass(ID), TM(TM) {}
  bool runOnFunction(Function &F) override;
};

class TMS340PassConfig : public TargetPassConfig {
public:
  TMS340PassConfig(TMS340TargetMachine &TM, PassManagerBase &PM)
      : TargetPassConfig(TM, PM) {}
  void addIRPasses() override;
  bool addInstSelector() override;

protected:
  void addPreEmitPass2() override;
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
TMS340RegisterInfo::getCalleeSavedRegs(const MachineFunction *MF) const {
  if (MF && MF->getFunction().getReturnType()->isIntegerTy(64))
    return CSR_TMS340Wide_SaveList;
  return CSR_TMS340_SaveList;
}

const uint32_t *
TMS340RegisterInfo::getCallPreservedMask(const MachineFunction &,
                                         CallingConv::ID) const {
  return CSR_TMS340_RegMask;
}

BitVector TMS340RegisterInfo::getReservedRegs(const MachineFunction &) const {
  BitVector Reserved(getNumRegs());
  markSuperRegs(Reserved, TMS340::SP);
  markSuperRegs(Reserved, TMS340::ST);
  markSuperRegs(Reserved, TMS340::Field0);
  markSuperRegs(Reserved, TMS340::Field1);
  // Indexed stack accesses and register arithmetic use the A register bank.
  for (MCPhysReg Reg : TMS340::GR32RegClass)
    if (getEncodingValue(Reg) & 0x10)
      markSuperRegs(Reserved, Reg);
  markSuperRegs(Reserved, TMS340::A13);
  markSuperRegs(Reserved, TMS340::A14);
  return Reserved;
}

bool TMS340RegisterInfo::isAsmClobberable(const MachineFunction &MF,
                                          MCRegister PhysReg) const {
  return PhysReg == TMS340::ST || PhysReg == TMS340::Field0 ||
         !getReservedRegs(MF).test(PhysReg);
}

static void materializeFrameAddress(MachineInstr &MI, Register Dst,
                                    int64_t BitOffset) {
  if (!isInt<32>(BitOffset) && !isUInt<32>(BitOffset))
    reportFatalUsageError("TMS340 frame address exceeds 32 bits");
  MachineBasicBlock &MBB = *MI.getParent();
  const auto &TII = *MI.getMF()->getSubtarget().getInstrInfo();
  BuildMI(MBB, MI, MI.getDebugLoc(), TII.get(TMS340::MOVErr), Dst)
      .addReg(TMS340::A13);
  if (BitOffset)
    BuildMI(MBB, MI, MI.getDebugLoc(),
            TII.get(isInt<16>(BitOffset) ? TMS340::ADDIW : TMS340::ADDIL), Dst)
        .addReg(Dst)
        .addImm(static_cast<int32_t>(BitOffset));
}

bool TMS340RegisterInfo::eliminateFrameIndex(MachineBasicBlock::iterator Where,
                                             int SPAdj, unsigned FIOperand,
                                             RegScavenger *RS) const {
  MachineInstr &MI = *Where;
  const MachineFrameInfo &MFI = MI.getMF()->getFrameInfo();
  if (SPAdj)
    reportFatalUsageError("unsupported TMS340 stack adjustment at frame index");
  if (MI.getOpcode() == TMS340::NativeFrameAddress) {
    int64_t Bits = MFI.getObjectOffset(MI.getOperand(FIOperand).getIndex()) * 8;
    materializeFrameAddress(MI, MI.getOperand(0).getReg(), Bits);
    MI.eraseFromParent();
    return true;
  }

  switch (MI.getOpcode()) {
  case TMS340::MOVEmor:
  case TMS340::MOVErmo:
  case TMS340::MOVBmor:
  case TMS340::MOVBrmo:
  case TMS340::LoadNarrowFrame:
  case TMS340::StoreNarrowFrame:
    break;
  default:
    reportFatalUsageError("unsupported TMS340 frame-index instruction");
  }

  MachineOperand &Base = MI.getOperand(FIOperand);
  MachineOperand &Disp = MI.getOperand(2);
  int64_t Offset = MFI.getObjectOffset(Base.getIndex()) * 8 + Disp.getImm();
  if (isInt<16>(Offset)) {
    Base.ChangeToRegister(TMS340::A13, false);
    Disp.setImm(Offset);
    return false;
  }

  assert(RS && "frame index elimination requires the TMS340 scavenger");
  Register Addr =
      RS->scavengeRegisterBackwards(TMS340::GR32RegClass, Where, false, SPAdj);
  RS->setRegUsed(Addr);
  materializeFrameAddress(MI, Addr, Offset);
  Base.ChangeToRegister(Addr, false, false, true);
  Disp.setImm(0);
  return false;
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

void TMS340InstrInfo::storeRegToStackSlot(MachineBasicBlock &MBB,
                                          MachineBasicBlock::iterator Where,
                                          Register Src, bool Kill, int FI,
                                          const TargetRegisterClass *, Register,
                                          MachineInstr::MIFlag Flags) const {
  MachineFunction &MF = *MBB.getParent();
  auto *MMO = MF.getMachineMemOperand(MachinePointerInfo::getFixedStack(MF, FI),
                                      MachineMemOperand::MOStore, 4,
                                      MF.getFrameInfo().getObjectAlign(FI));
  BuildMI(MBB, Where, DebugLoc(), get(TMS340::MOVErmo))
      .addFrameIndex(FI)
      .addReg(Src, getKillRegState(Kill))
      .addImm(0)
      .addImm(1)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

void TMS340InstrInfo::loadRegFromStackSlot(MachineBasicBlock &MBB,
                                           MachineBasicBlock::iterator Where,
                                           Register Dst, int FI,
                                           const TargetRegisterClass *,
                                           Register, unsigned SubReg,
                                           MachineInstr::MIFlag Flags) const {
  if (SubReg)
    reportFatalUsageError("unsupported TMS340 spill subregister");

  MachineFunction &MF = *MBB.getParent();
  auto *MMO = MF.getMachineMemOperand(MachinePointerInfo::getFixedStack(MF, FI),
                                      MachineMemOperand::MOLoad, 4,
                                      MF.getFrameInfo().getObjectAlign(FI));
  BuildMI(MBB, Where, DebugLoc(), get(TMS340::MOVEmor), Dst)
      .addFrameIndex(FI)
      .addImm(0)
      .addImm(1)
      .addMemOperand(MMO)
      .setMIFlag(Flags);
}

void TMS340InstrInfo::expandPixelBlock(MachineInstr &MI, unsigned Opcode,
                                       ArrayRef<MCPhysReg> Inputs) const {
  const auto &Op = get(Opcode);
  const auto &TRI = *MI.getMF()->getSubtarget().getRegisterInfo();
  MachineBasicBlock &MBB = *MI.getParent();
  auto Where = MI.getIterator();
  const DebugLoc &DL = MI.getDebugLoc();
  SmallVector<MCPhysReg, 10> Saved(Inputs);
  for (MCPhysReg Reg : Op.implicit_defs())
    if (!llvm::is_contained(Saved, Reg))
      Saved.push_back(Reg);

  uint16_t Mask = 0;
  for (MCPhysReg Reg : Saved)
    Mask |= uint16_t(1) << (TRI.getEncodingValue(Reg) & 15);

  auto Save = BuildMI(MBB, Where, DL, get(TMS340::MMTM), TMS340::B15)
                  .addReg(TMS340::B15)
                  .addImm(reverseBits(Mask));
  for (MCPhysReg Reg : Saved)
    Save.addReg(Reg, RegState::Implicit);

  // A single pseudo can read the same input register more than once.
  // Carry kills to the last move that reads each register.
  SmallDenseMap<Register, std::pair<unsigned, bool>, 16> LastUses;
  for (unsigned Index = 0; Index != Inputs.size(); ++Index) {
    const auto &Operand = MI.getOperand(Index);
    auto &[LastIndex, Killed] = LastUses[Operand.getReg()];
    LastIndex = Index;
    Killed |= Operand.isKill();
  }
  for (auto [Index, Reg] : llvm::enumerate(Inputs)) {
    auto Operand = MI.getOperand(Index);
    auto [LastIndex, Killed] = LastUses.lookup(Operand.getReg());
    Operand.setIsKill(Killed && Index == LastIndex);
    BuildMI(MBB, Where, DL, get(TMS340::MOVErr), Reg).add(Operand);
  }
  auto Block = BuildMI(MBB, Where, DL, Op);
  if (Opcode == TMS340::LINE)
    Block.addImm(0);

  auto Restore = BuildMI(MBB, Where, DL, get(TMS340::MMFM), TMS340::B15)
                     .addReg(TMS340::B15)
                     .addImm(Mask);
  for (MCPhysReg Reg : Saved)
    Restore.addReg(Reg, RegState::ImplicitDefine);
}

bool TMS340InstrInfo::expandPostRAPseudo(MachineInstr &MI) const {
  MachineBasicBlock &MBB = *MI.getParent();
  auto Where = MI.getIterator();
  switch (MI.getOpcode()) {
  case TMS340::MulLow:
    // An odd destination keeps only the low word and leaves the next register
    // untouched. The register class enforced this constraint before allocation.
    MI.setDesc(get(TMS340::MPYSrr));
    return true;
  case TMS340::DivSigned:
    MI.setDesc(get(TMS340::DIVSrr));
    return true;
  case TMS340::DivUnsigned:
    MI.setDesc(get(TMS340::DIVUrr));
    return true;
  case TMS340::CallWide:
    MI.setDesc(get(TMS340::CALL));
    return true;
  case TMS340::CallAbsWide:
    MI.setDesc(get(TMS340::CALLA));
    return true;
  case TMS340::FillRect:
    expandPixelBlock(MI, TMS340::FILLL,
                     {TMS340::B2, TMS340::B3, TMS340::B7, TMS340::B9});
    break;
  case TMS340::BlitRect:
    expandPixelBlock(
        MI, TMS340::PIXBLTLL,
        {TMS340::B0, TMS340::B1, TMS340::B2, TMS340::B3, TMS340::B7});
    break;
  case TMS340::DrawLine:
    expandPixelBlock(MI, TMS340::LINE,
                     {TMS340::B0, TMS340::B2, TMS340::B3, TMS340::B4,
                      TMS340::B5, TMS340::B6, TMS340::B7, TMS340::B8,
                      TMS340::B9, TMS340::B10, TMS340::B11, TMS340::B12,
                      TMS340::B13});
    break;
  case TMS340::SaveProgramSP:
    BuildMI(MBB, Where, MI.getDebugLoc(), get(TMS340::MOVErmd), TMS340::SP)
        .addReg(TMS340::A14)
        .addReg(TMS340::SP)
        .addImm(1);
    break;
  case TMS340::ReserveResult:
    BuildMI(MBB, Where, MI.getDebugLoc(), get(TMS340::ADDIW), TMS340::A14)
        .addReg(TMS340::A14)
        .add(MI.getOperand(0));
    break;
  case TMS340::PopResult:
    for (int64_t I = MI.getOperand(0).getImm(); I != 0; --I)
      BuildMI(MBB, Where, MI.getDebugLoc(), get(TMS340::MOVEmdr),
              I == 1 ? TMS340::A8 : TMS340::A9)
          .addReg(TMS340::A14, RegState::Define)
          .addReg(TMS340::A14)
          .addImm(1);
    break;
  case TMS340::PushArgument:
    BuildMI(MBB, Where, MI.getDebugLoc(), get(TMS340::MOVErmp), TMS340::A14)
        .add(MI.getOperand(0))
        .addReg(TMS340::A14)
        .addImm(1);
    break;
  default:
    return false;
  }
  MI.eraseFromParent();
  return true;
}

static unsigned getCompareBranchOpcode(const MachineOperand &RHS) {
  if (RHS.isReg())
    return TMS340::CmpRegBranch;
  return isInt<16>(RHS.getImm()) ? TMS340::CmpWordBranch
                                 : TMS340::CmpLongBranch;
}

static std::optional<unsigned> getBranchCondition(const MachineInstr &MI) {
  if (MI.getOpcode() == TMS340::JRUC && MI.getOperand(0).isMBB())
    return JumpAlways;
  switch (MI.getOpcode()) {
  case TMS340::CmpRegBranch:
  case TMS340::CmpWordBranch:
  case TMS340::CmpLongBranch:
    return MI.getOperand(1).getImm();
  default:
    return std::nullopt;
  }
}

bool TMS340InstrInfo::analyzeBranch(MachineBasicBlock &MBB,
                                    MachineBasicBlock *&TBB,
                                    MachineBasicBlock *&FBB,
                                    SmallVectorImpl<MachineOperand> &Cond,
                                    bool AllowModify) const {
  TBB = FBB = nullptr;
  Cond.clear();
  MachineInstr *Unconditional = nullptr;
  for (MachineInstr &MI : MBB.terminators()) {
    if (MI.isDebugInstr())
      continue;
    auto Code = getBranchCondition(MI);
    if (!Code || Unconditional)
      return true;
    MachineBasicBlock *Dest = MI.getOperand(0).getMBB();
    if (*Code == JumpAlways) {
      Unconditional = &MI;
      (TBB ? FBB : TBB) = Dest;
    } else {
      if (TBB || *Code < JumpLS)
        return true;
      TBB = Dest;
      Cond.append({MI.getOperand(1), MI.getOperand(2), MI.getOperand(3)});
    }
  }

  if (AllowModify && Unconditional &&
      MBB.isLayoutSuccessor(Unconditional->getOperand(0).getMBB())) {
    (FBB ? FBB : TBB) = nullptr;
    Unconditional->eraseFromParent();
  }
  return false;
}

unsigned TMS340InstrInfo::insertBranch(
    MachineBasicBlock &MBB, MachineBasicBlock *TBB, MachineBasicBlock *FBB,
    ArrayRef<MachineOperand> Cond, const DebugLoc &DL, int *BytesAdded) const {
  assert(TBB && (Cond.empty() ? !FBB : Cond.size() == 3));
  unsigned Opcode =
      Cond.empty() ? TMS340::JRUC : getCompareBranchOpcode(Cond.back());
  auto Branch = BuildMI(&MBB, DL, get(Opcode)).addMBB(TBB);
  for (const auto &Op : Cond)
    Branch.add(Op);
  if (FBB)
    BuildMI(&MBB, DL, get(TMS340::JRUC)).addMBB(FBB);
  unsigned Count = FBB ? 2 : 1;
  if (BytesAdded)
    *BytesAdded =
        getInstSizeInBytes(*Branch) + (FBB ? get(TMS340::JRUC).getSize() : 0);
  return Count;
}

unsigned TMS340InstrInfo::removeBranch(MachineBasicBlock &MBB,
                                       int *BytesRemoved) const {
  unsigned Count = 0;
  if (BytesRemoved)
    *BytesRemoved = 0;
  for (auto I = MBB.getLastNonDebugInstr();
       I != MBB.end() && getBranchCondition(*I);
       I = MBB.getLastNonDebugInstr()) {
    if (BytesRemoved)
      *BytesRemoved += getInstSizeInBytes(*I);
    I->eraseFromParent();
    ++Count;
  }
  return Count;
}

bool TMS340InstrInfo::reverseBranchCondition(
    SmallVectorImpl<MachineOperand> &Cond) const {
  if (Cond.size() != 3 || Cond.front().getImm() < JumpLS)
    return true;
  Cond.front().setImm(Cond.front().getImm() ^ 1);
  return false;
}

unsigned TMS340InstrInfo::getInstSizeInBytes(const MachineInstr &MI) const {
  if (MI.getOpcode() == TMS340::CmpWordBranch &&
      MI.getMF()->getSubtarget().hasFeature(TMS340::FeatureTMS34020) &&
      MI.getOperand(3).getImm() >= 1 && MI.getOperand(3).getImm() <= 32)
    return 4;
  return MI.getDesc().getSize();
}

TMS340TargetLowering::TMS340TargetLowering(const TargetMachine &TM,
                                           const TargetSubtargetInfo &STI)
    : TargetLowering(TM, STI) {
  addRegisterClass(MVT::i32, &TMS340::GR32RegClass);
  computeRegisterProperties(STI.getRegisterInfo());
  setMinFunctionAlignment(Align(2));
  setBooleanContents(ZeroOrOneBooleanContent);
  setOperationAction(ISD::BRCOND, MVT::Other, Expand);
  setOperationAction(ISD::BR_CC, MVT::i32, Custom);
  setOperationAction(ISD::ADDRSPACECAST, MVT::i32, Custom);
  setOperationAction(ISD::DYNAMIC_STACKALLOC, MVT::i32, Custom);
  setOperationAction({ISD::STACKSAVE, ISD::STACKRESTORE}, MVT::Other, Custom);
  setOperationAction(ISD::VASTART, MVT::Other, Custom);
  setOperationAction({ISD::VACOPY, ISD::VAEND}, MVT::Other, Expand);
  setOperationAction(ISD::VAARG, MVT::Other, Custom);
  setOperationAction(ISD::ROTL, MVT::i32, Legal);
  setTargetDAGCombine(ISD::ROTL);
  setOperationAction(ISD::PTRADD, MVT::i32, Legal);
  setIndexedLoadAction({ISD::POST_INC}, MVT::i32, Legal);
  setOperationAction(ISD::ROTR, MVT::i32, Expand);
  setOperationAction(ISD::SELECT, MVT::i32, Expand);
  setOperationAction({ISD::SDIVREM, ISD::UDIVREM, ISD::SMUL_LOHI,
                      ISD::UMUL_LOHI, ISD::MULHS, ISD::MULHU, ISD::SHL_PARTS,
                      ISD::SRL_PARTS, ISD::SRA_PARTS, ISD::CTLZ, ISD::CTTZ,
                      ISD::CTPOP, ISD::FSHL, ISD::FSHR},
                     MVT::i32, Expand);
  setOperationAction(ISD::CTLZ_ZERO_POISON, MVT::i32, Legal);
  setOperationAction(ISD::CTTZ_ZERO_POISON, MVT::i32,
                     STI.hasFeature(TMS340::FeatureTMS34020) ? Legal : Custom);
  setOperationAction(ISD::SELECT_CC, MVT::i32, Custom);
  setOperationAction(ISD::SETCC, MVT::i32, Custom);
  for (ISD::LoadExtType Ext : {ISD::EXTLOAD, ISD::SEXTLOAD, ISD::ZEXTLOAD})
    setLoadExtAction(Ext, MVT::i32, MVT::i1, Promote);
  setOperationAction(ISD::SIGN_EXTEND_INREG, MVT::i1, Expand);
  for (MVT Width : {MVT::i8, MVT::i16}) {
    for (ISD::LoadExtType Ext : {ISD::EXTLOAD, ISD::SEXTLOAD, ISD::ZEXTLOAD})
      setLoadExtAction(Ext, MVT::i32, Width, Legal);
    setTruncStoreAction(MVT::i32, Width, Legal);
    setOperationAction(ISD::SIGN_EXTEND_INREG, Width, Expand);
  }
}

bool TMS340TargetLowering::allowsMisalignedMemoryAccesses(
    EVT VT, unsigned AddrSpace, Align, MachineMemOperand::Flags,
    unsigned *Fast) const {
  if (AddrSpace || (VT != MVT::i8 && VT != MVT::i16 && VT != MVT::i32))
    return false;
  if (Fast)
    *Fast = 1;
  return true;
}

std::pair<unsigned, const TargetRegisterClass *>
TMS340TargetLowering::getRegForInlineAsmConstraint(
    const TargetRegisterInfo *TRI, StringRef Constraint, MVT VT) const {
  if (Constraint == "r" && VT.isScalarInteger() && VT.bitsLE(MVT::i32))
    return {0, &TMS340::GR32RegClass};
  if (Constraint == "{st}" || Constraint == "{cc}")
    return {TMS340::ST, &TMS340::StatusRegsRegClass};
  if (Constraint == "{f0}")
    return {TMS340::Field0, &TMS340::StatusRegsRegClass};
  return TargetLowering::getRegForInlineAsmConstraint(TRI, Constraint, VT);
}

TargetLowering::ConstraintType
TMS340TargetLowering::getConstraintType(StringRef Constraint) const {
  if (Constraint == "I" || Constraint == "J")
    return C_Immediate;
  return TargetLowering::getConstraintType(Constraint);
}

void TMS340TargetLowering::LowerAsmOperandForConstraint(
    SDValue Op, StringRef Constraint, std::vector<SDValue> &Ops,
    SelectionDAG &DAG) const {
  if (Constraint != "I" && Constraint != "J") {
    TargetLowering::LowerAsmOperandForConstraint(Op, Constraint, Ops, DAG);
    if (Constraint == "i" && !Ops.empty()) {
      if (const auto *Global = dyn_cast<GlobalAddressSDNode>(Ops.back())) {
        int32_t BitOffset = uint32_t(Global->getOffset()) << 3;
        Ops.back() = DAG.getTargetGlobalAddress(
            Global->getGlobal(), SDLoc(Op), Global->getValueType(0), BitOffset);
      }
    }
    return;
  }
  const auto *Imm = dyn_cast<ConstantSDNode>(Op);
  if (!Imm)
    return;
  const APInt &Value = Imm->getAPIntValue();
  if (Constraint == "I" ? Value.uge(1) && Value.ule(32)
                        : Value.isSignedIntN(16))
    Ops.push_back(
        DAG.getTargetConstant(Value.sextOrTrunc(64), SDLoc(Op), MVT::i64));
}

bool TMS340TargetLowering::isOffsetFoldingLegal(
    const GlobalAddressSDNode *GA) const {
  return GA->getAddressSpace() == 0 && isa<GlobalVariable>(GA->getGlobal());
}

EVT TMS340TargetLowering::getSetCCResultType(const DataLayout &DL,
                                             LLVMContext &Context,
                                             EVT VT) const {
  if (VT == MVT::i32)
    return MVT::i32;
  return TargetLowering::getSetCCResultType(DL, Context, VT);
}

static unsigned getJumpCondition(ISD::CondCode CC) {
  switch (CC) {
  case ISD::SETULE:
    return JumpLS;
  case ISD::SETUGT:
    return JumpHI;
  case ISD::SETLT:
    return JumpLT;
  case ISD::SETGE:
    return JumpGE;
  case ISD::SETLE:
    return JumpLE;
  case ISD::SETGT:
    return JumpGT;
  case ISD::SETULT:
    return JumpLO;
  case ISD::SETUGE:
    return JumpHS;
  case ISD::SETEQ:
    return JumpEQ;
  case ISD::SETNE:
    return JumpNE;
  default:
    llvm_unreachable("unexpected TMS340 integer condition");
  }
}

// Byte-addressed IR values and native bit addresses differ by a rotation.
static bool isConstantValue(SDValue Value, uint64_t Expected) {
  const auto *C = dyn_cast<ConstantSDNode>(Value);
  return C && C->getZExtValue() == Expected;
}

static SDValue getNativeAddress(SDValue Address) {
  if (Address.getOpcode() == ISD::ROTL && Address.getValueType() == MVT::i32 &&
      isConstantValue(Address.getOperand(1), 29))
    return Address.getOperand(0);
  return SDValue();
}

SDValue TMS340TargetLowering::PerformDAGCombine(SDNode *N,
                                                DAGCombinerInfo &DCI) const {
  if (N->getOpcode() != ISD::ROTL || N->getValueType(0) != MVT::i32 ||
      !isConstantValue(N->getOperand(1), 3))
    return SDValue();
  SDValue Address = N->getOperand(0);
  if (Address.getOpcode() != ISD::PTRADD ||
      !Address->getFlags().hasInBounds() ||
      !isConstantValue(Address.getOperand(1), 4))
    return SDValue();
  SDValue Native = getNativeAddress(Address.getOperand(0));
  if (!Native)
    return SDValue();
  SelectionDAG &DAG = DCI.DAG;
  SDLoc DL(N);
  SDValue Bits = DAG.getConstant(32, DL, MVT::i32);
  SDValue ByteBase = Address.getOperand(0);
  if (ByteBase->hasNUsesOfValue(2, ByteBase.getResNo()) &&
      Address.hasOneUse()) {
    for (SDUse &Use : ByteBase->uses()) {
      auto *Load = dyn_cast<LoadSDNode>(Use.getUser());
      if (!Load || Load->getBasePtr() != ByteBase ||
          Load->getMemoryVT() != MVT::i32 || Load->getAddressSpace() ||
          Load->getAddressingMode() != ISD::UNINDEXED ||
          Load->getExtensionType() != ISD::NON_EXTLOAD ||
          Load->hasPredecessor(N))
        continue;
      SDValue Post =
          DAG.getIndexedLoad(SDValue(Load, 0), DL, Native, Bits, ISD::POST_INC);
      DCI.CombineTo(Load, Post, Post.getValue(2));
      return Post.getValue(1);
    }
  }
  return DAG.getNode(ISD::ADD, DL, MVT::i32, Native, Bits);
}

static SDValue rotatePointer(SelectionDAG &DAG, const SDLoc &DL, SDValue Value,
                             unsigned Count) {
  return DAG.getNode(ISD::ROTL, DL, MVT::i32, Value,
                     DAG.getConstant(Count, DL, MVT::i32));
}

bool TMS340SelectionDAGInfo::shouldPreferTargetMemcpy(
    const SelectionDAG &DAG, uint64_t Size, Align DstAlign, Align SrcAlign,
    bool IsVolatile, unsigned DstAS, unsigned SrcAS) const {
  if (IsVolatile || DstAS || SrcAS || DstAlign < Align(4) ||
      SrcAlign < Align(4))
    return false;
  return Size == 32 || (Size == 128 &&
                        DAG.getSubtarget().hasFeature(TMS340::FeatureTMS34020));
}

SDValue TMS340SelectionDAGInfo::EmitTargetCodeForMemcpy(
    SelectionDAG &DAG, const SDLoc &DL, SDValue Chain, SDValue Dst, SDValue Src,
    SDValue Size, Align DstAlign, Align SrcAlign, bool IsVolatile, bool,
    bool &IsTailCall, MachinePointerInfo DstPtrInfo,
    MachinePointerInfo SrcPtrInfo) const {
  IsTailCall = false;
  auto *Bytes = dyn_cast<ConstantSDNode>(Size);
  if (!Bytes || !shouldPreferTargetMemcpy(
                    DAG, Bytes->getZExtValue(), DstAlign, SrcAlign, IsVolatile,
                    DstPtrInfo.getAddrSpace(), SrcPtrInfo.getAddrSpace()))
    return SDValue();

  SDValue NativeDst = getNativeAddress(Dst);
  if (!NativeDst)
    NativeDst = rotatePointer(DAG, DL, Dst, 3);
  SDValue NativeSrc = getNativeAddress(Src);
  if (!NativeSrc)
    NativeSrc = rotatePointer(DAG, DL, Src, 3);
  MachineFunction &MF = DAG.getMachineFunction();
  auto RecordCopy = [&](MachineSDNode *Copy, unsigned Offset, unsigned Count) {
    auto *Read = MF.getMachineMemOperand(SrcPtrInfo.getWithOffset(Offset),
                                         MachineMemOperand::MOLoad, Count,
                                         commonAlignment(SrcAlign, Offset));
    auto *Write = MF.getMachineMemOperand(DstPtrInfo.getWithOffset(Offset),
                                          MachineMemOperand::MOStore, Count,
                                          commonAlignment(DstAlign, Offset));
    DAG.setNodeMemRefs(Copy, {Read, Write});
    return SDValue(Copy, 0);
  };

  if (Bytes->getZExtValue() == 128)
    return RecordCopy(DAG.getMachineNode(TMS340::CopyBlock128, DL, MVT::Other,
                                         {NativeSrc, NativeDst, Chain}),
                      0, 128);

  SDValue Field = DAG.getTargetConstant(1, DL, MVT::i32);
  for (unsigned Offset = 0; Offset != 32; Offset += 4) {
    SDValue Bits = DAG.getTargetConstant(Offset * 8, DL, MVT::i32);
    Chain = RecordCopy(
        DAG.getMachineNode(TMS340::MOVEmomo, DL, MVT::Other,
                           {NativeDst, NativeSrc, Bits, Bits, Field, Chain}),
        Offset, 4);
  }
  return Chain;
}

SDValue TMS340TargetLowering::LowerOperation(SDValue Op,
                                             SelectionDAG &DAG) const {
  SDLoc DL(Op);
  if (Op.getOpcode() == ISD::CTTZ_ZERO_POISON) {
    // Isolate the low bit and turn the leading-zero count into its index.
    SDValue X = Op.getOperand(0);
    SDValue LowBit = DAG.getNode(ISD::AND, DL, MVT::i32, X,
                                 DAG.getNegative(X, DL, MVT::i32));
    SDValue Leading = DAG.getNode(ISD::CTLZ_ZERO_POISON, DL, MVT::i32, LowBit);
    return DAG.getNode(ISD::XOR, DL, MVT::i32, Leading,
                       DAG.getConstant(31, DL, MVT::i32));
  }
  if (Op.getOpcode() == ISD::VASTART) {
    const auto &MF = DAG.getMachineFunction();
    int FI = MF.getInfo<TMS340MachineFunctionInfo>()->VarArgsFrameIndex;
    SDValue Cursor = rotatePointer(DAG, DL, DAG.getFrameIndex(FI, MVT::i32), 3);
    const Value *List = cast<SrcValueSDNode>(Op.getOperand(2))->getValue();
    return DAG.getStore(Op.getOperand(0), DL, Cursor, Op.getOperand(1),
                        MachinePointerInfo(List), Align(1));
  }
  if (Op.getOpcode() == ISD::VAARG)
    reportFatalUsageError("TMS340 requires target-lowered va_arg accesses");
  if (Op.getOpcode() == ISD::DYNAMIC_STACKALLOC ||
      Op.getOpcode() == ISD::STACKSAVE || Op.getOpcode() == ISD::STACKRESTORE)
    reportFatalUsageError(
        "TMS340 does not support dynamic program-stack allocation");
  if (Op.getOpcode() == ISD::ADDRSPACECAST) {
    const auto *Cast = cast<AddrSpaceCastSDNode>(Op.getNode());
    unsigned Src = Cast->getSrcAddressSpace();
    unsigned Dst = Cast->getDestAddressSpace();
    if ((Src == 0 && Dst == 1) || (Src == 1 && Dst == 0))
      return DAG.getNode(ISD::ROTL, DL, MVT::i32, Op.getOperand(0),
                         DAG.getConstant(Src == 0 ? 3 : 29, DL, MVT::i32));
    reportFatalUsageError("unsupported TMS340 address space conversion");
  }
  if (Op.getOpcode() == ISD::BR_CC) {
    SDValue Code = DAG.getTargetConstant(
        getJumpCondition(Op.getOperandCondCode(1)), DL, MVT::i32);
    return DAG.getNode(TMS340ISD::BR_CC, DL, MVT::Other, Op.getOperand(4), Code,
                       Op.getOperand(2), Op.getOperand(3), Op.getOperand(0));
  }

  assert((Op.getOpcode() == ISD::SELECT_CC || Op.getOpcode() == ISD::SETCC) &&
         "unexpected TMS340 custom operation");
  bool IsSetCC = Op.getOpcode() == ISD::SETCC;
  SDValue True = IsSetCC ? DAG.getConstant(1, DL, MVT::i32) : Op.getOperand(2);
  SDValue False = IsSetCC ? DAG.getConstant(0, DL, MVT::i32) : Op.getOperand(3);
  SDValue Code = DAG.getTargetConstant(
      getJumpCondition(Op.getOperandCondCode(IsSetCC ? 2 : 4)), DL, MVT::i32);
  return DAG.getNode(TMS340ISD::SELECT_CC, DL, MVT::i32, True, False, Code,
                     Op.getOperand(0), Op.getOperand(1));
}

MachineBasicBlock *TMS340TargetLowering::EmitInstrWithCustomInserter(
    MachineInstr &MI, MachineBasicBlock *MBB) const {
  MachineFunction &MF = *MBB->getParent();
  const auto &TII = *MF.getSubtarget().getInstrInfo();
  auto *False = MF.CreateMachineBasicBlock(MBB->getBasicBlock());
  auto *True = MF.CreateMachineBasicBlock(MBB->getBasicBlock());
  auto *Join = MF.CreateMachineBasicBlock(MBB->getBasicBlock());
  auto Insert = std::next(MBB->getIterator());
  MF.insert(Insert, False);
  MF.insert(Insert, True);
  MF.insert(Insert, Join);
  Join->splice(Join->begin(), MBB, std::next(MI.getIterator()), MBB->end());
  Join->transferSuccessorsAndUpdatePHIs(MBB);
  MBB->addSuccessor(False);
  MBB->addSuccessor(True);
  False->addSuccessor(Join);
  True->addSuccessor(Join);

  const DebugLoc &DL = MI.getDebugLoc();
  TII.insertBranch(*MBB, True, nullptr,
                   {MI.getOperand(3), MI.getOperand(4), MI.getOperand(5)}, DL);
  TII.insertUnconditionalBranch(*False, Join, DL);
  BuildMI(*Join, Join->begin(), DL, TII.get(TargetOpcode::PHI),
          MI.getOperand(0).getReg())
      .addReg(MI.getOperand(1).getReg())
      .addMBB(True)
      .addReg(MI.getOperand(2).getReg())
      .addMBB(False);
  MI.eraseFromParent();
  return Join;
}

static unsigned stackArgWords(Type *Ty) {
  if (Ty->isIntegerTy(64) || Ty->isDoubleTy())
    return 2;
  if (Ty->isPointerTy() || Ty->isFloatTy() ||
      (Ty->isIntegerTy() && Ty->getIntegerBitWidth() <= 32))
    return 1;
  return 0;
}

template <typename TypeRange>
static unsigned countStackArgWords(const TypeRange &Types) {
  unsigned Words = 0;
  for (Type *Ty : Types) {
    unsigned Size = stackArgWords(Ty);
    if (!Size)
      reportFatalUsageError("TMS340 calls require supported scalar arguments");
    Words += Size;
  }
  return Words;
}

static SDValue assertScalarExtension(SelectionDAG &DAG, const SDLoc &DL,
                                     SDValue Value, const ISD::InputArg &Arg) {
  if (Arg.ArgVT.bitsLT(MVT::i32) && (Arg.Flags.isSExt() || Arg.Flags.isZExt()))
    return DAG.getNode(Arg.Flags.isSExt() ? ISD::AssertSext : ISD::AssertZext,
                       DL, MVT::i32, Value, DAG.getValueType(Arg.ArgVT));
  return Value;
}

static uint64_t getByValSlotSize(const ISD::ArgFlagsTy &Flags) {
  if (Flags.getNonZeroMemAlign() > Align(4))
    reportFatalUsageError("unsupported TMS340 by-value argument alignment");
  return alignTo(std::max(1U, Flags.getByValSize()), 4);
}

static SDValue selectResultDestination(SelectionDAG &DAG, const SDLoc &DL,
                                       const Argument &Param, SDValue Dest) {
  Type *ResultType = Param.getParamStructRetType();
  const DataLayout &Layout = DAG.getDataLayout();
  Align Alignment =
      Param.getParamAlign().value_or(Layout.getABITypeAlign(ResultType));
  // TI permits a zero destination when the caller discards the result.
  auto &MFI = DAG.getMachineFunction().getFrameInfo();
  uint64_t Size = Layout.getTypeAllocSize(ResultType).getFixedValue();
  int FI = MFI.CreateStackObject(std::max<uint64_t>(1, Size), Alignment, false);
  return DAG.getSelectCC(DL, Dest, DAG.getConstant(0, DL, MVT::i32),
                         DAG.getFrameIndex(FI, MVT::i32), Dest, ISD::SETEQ);
}

SDValue TMS340TargetLowering::LowerFormalArguments(
    SDValue Chain, CallingConv::ID CC, bool IsVarArg,
    const SmallVectorImpl<ISD::InputArg> &Ins, const SDLoc &DL,
    SelectionDAG &DAG, SmallVectorImpl<SDValue> &InVals) const {
  MachineFunction &MF = DAG.getMachineFunction();
  const Function &F = MF.getFunction();
  if (CC != CallingConv::C && CC != CallingConv::Fast)
    reportFatalUsageError("TMS340 code generation requires C calls");
  if (TMS340FrameLowering::isInterrupt(MF) &&
      (!F.getReturnType()->isVoidTy() || !F.arg_empty() || IsVarArg ||
       F.hasFnAttribute(Attribute::Naked)))
    reportFatalUsageError(
        "TMS340 interrupt handler requires a framed void (void) function");
  if (Ins.size() != countStackArgWords(F.getFunctionType()->params()))
    reportFatalUsageError("unsupported TMS340 argument legalization");

  // Fixed frame indices use byte offsets from the incoming A14. The
  // corresponding hardware addresses are converted to bits after layout.
  auto &MFI = MF.getFrameInfo();
  // The hidden result is always nearest A14, even when the IR lists it second.
  int64_t Offset = F.hasStructRetAttr() ? -4 : 0;
  int VarArgsStart = 0;
  unsigned FirstWord = 0;
  for (const Argument &Param : F.args()) {
    unsigned Words = stackArgWords(Param.getType());
    ArrayRef<ISD::InputArg> Parts = ArrayRef(Ins).slice(FirstWord, Words);
    FirstWord += Words;
    const ISD::ArgFlagsTy &Flags = Parts.front().Flags;
    if (Flags.isByRef() || Flags.isNest() || Flags.isInAlloca() ||
        Flags.isPreallocated() ||
        !llvm::all_of(
            Parts, [](const ISD::InputArg &Arg) { return Arg.VT == MVT::i32; }))
      reportFatalUsageError("unsupported TMS340 argument attributes");

    bool ByVal = Flags.isByVal();
    uint64_t Size = ByVal ? getByValSlotSize(Flags) : 4 * Words;
    if (!Flags.isSRet())
      Offset -= static_cast<int64_t>(Size);
    int FI = MFI.CreateFixedObject(Size, Flags.isSRet() ? -4 : Offset, !ByVal,
                                   ByVal);
    if (!Flags.isSRet() || !VarArgsStart)
      VarArgsStart = FI;
    SDValue Address = DAG.getFrameIndex(FI, MVT::i32);
    if (ByVal) {
      InVals.push_back(Address);
      continue;
    }

    for (unsigned Part = 0; Part != Words; ++Part) {
      unsigned PartOffset = Part * 4;
      SDValue Ptr =
          DAG.getObjectPtrOffset(DL, Address, TypeSize::getFixed(PartOffset));
      SDValue Load = DAG.getLoad(
          MVT::i32, DL, Chain, Ptr,
          MachinePointerInfo::getFixedStack(MF, FI, PartOffset), Align(4));
      SDValue Value = Param.getType()->isPointerTy()
                          ? rotatePointer(DAG, DL, Load, 29)
                          : Load;
      if (Flags.isSRet())
        Value = selectResultDestination(DAG, DL, Param, Value);
      InVals.push_back(assertScalarExtension(DAG, DL, Value, Parts[Part]));
      Chain = Load.getValue(1);
    }
  }
  if (IsVarArg) {
    if (!VarArgsStart)
      VarArgsStart = MFI.CreateFixedObject(4, Offset, true);
    MF.getInfo<TMS340MachineFunctionInfo>()->VarArgsFrameIndex = VarArgsStart;
  }
  return Chain;
}

SDValue
TMS340TargetLowering::LowerReturn(SDValue Chain, CallingConv::ID, bool,
                                  const SmallVectorImpl<ISD::OutputArg> &Outs,
                                  const SmallVectorImpl<SDValue> &OutVals,
                                  const SDLoc &DL, SelectionDAG &DAG) const {
  const MachineFunction &MF = DAG.getMachineFunction();
  if (TMS340FrameLowering::isInterrupt(MF))
    return DAG.getNode(TMS340ISD::RETI, DL, MVT::Other, Chain);

  const Function &F = MF.getFunction();
  Type *RetTy = F.getReturnType();
  unsigned CleanupWords =
      TMS340FrameLowering::savesProgramStackPointer(F) ? 2 : 0;
  SDValue Cleanup = DAG.getTargetConstant(CleanupWords, DL, MVT::i32);
  if (Outs.empty())
    return DAG.getNode(TMS340ISD::RET, DL, MVT::Other, Chain, Cleanup);
  if (Outs.size() != stackArgWords(RetTy) ||
      !llvm::all_of(
          Outs, [](const ISD::OutputArg &Arg) { return Arg.VT == MVT::i32; }))
    reportFatalUsageError(
        "TMS340 code generation requires scalar or void returns");

  SmallVector<SDValue, 5> RetOps{Chain, Cleanup};
  SDValue Glue;
  for (auto [Index, Part] : llvm::enumerate(OutVals)) {
    SDValue Value = Part;
    Register Reg = Index == 0 ? TMS340::A8 : TMS340::A9;
    if (RetTy->isPointerTy())
      Value = rotatePointer(DAG, DL, Value, 3);
    Chain = DAG.getCopyToReg(Chain, DL, Reg, Value, Glue);
    Glue = Chain.getValue(1);
    RetOps.push_back(DAG.getRegister(Reg, MVT::i32));
  }
  RetOps[0] = Chain;
  RetOps.push_back(Glue);
  return DAG.getNode(TMS340ISD::RET, DL, MVT::Other, RetOps);
}

static SDValue pushByValArgument(SelectionDAG &DAG, const SDLoc &DL,
                                 SDValue Chain, SDValue Source,
                                 const ISD::ArgFlagsTy &Flags) {
  const uint64_t Size = Flags.getByValSize();
  const Align Alignment = Flags.getNonZeroMemAlign();
  const uint64_t SlotSize = getByValSlotSize(Flags);
  for (uint64_t Offset = 0; Offset < SlotSize; Offset += 4) {
    SDValue Word = DAG.getConstant(0, DL, MVT::i32);
    // Push the low-addressed word first. Read only the payload of a
    // partial word and leave the slot padding zero.
    uint64_t Bytes = std::min<uint64_t>(4, Size - Offset);
    for (uint64_t Copied = 0; Copied < Bytes;) {
      uint64_t Width = llvm::bit_floor(Bytes - Copied);
      uint64_t At = Offset + Copied;
      SDValue Address =
          DAG.getObjectPtrOffset(DL, Source, TypeSize::getFixed(At));
      MachinePointerInfo PtrInfo = MachinePointerInfo().getWithOffset(At);
      Align LoadAlign = commonAlignment(Alignment, At);
      MVT MemVT = MVT::getIntegerVT(8 * Width);
      SDValue Part = DAG.getExtLoad(ISD::ZEXTLOAD, DL, MVT::i32, Chain, Address,
                                    PtrInfo, MemVT, LoadAlign);
      Chain = Part.getValue(1);
      if (Copied)
        Part = DAG.getNode(ISD::SHL, DL, MVT::i32, Part,
                           DAG.getConstant(Copied * 8, DL, MVT::i32));
      Word = DAG.getNode(ISD::OR, DL, MVT::i32, Word, Part);
      Copied += Width;
    }
    Chain = DAG.getNode(TMS340ISD::PUSH_ARGUMENT, DL, MVT::Other, Chain, Word);
  }
  return Chain;
}

static bool usesTMS34082(const Function &F, bool Enabled) {
  if (F.hasFnAttribute(Attribute::StrictFP) ||
      F.hasFnAttribute("tms340-interrupt"))
    return false;

  SmallVector<StringRef, 4> Features;
  F.getFnAttribute("target-features").getValueAsString().split(Features, ',');
  for (StringRef Feature : Features)
    if (Feature == "+tms34082" || Feature == "-tms34082")
      Enabled = Feature.front() == '+';
  return Enabled;
}

static Value *getFPUOperandBits(IRBuilder<> &Builder, Value *Operand) {
  // Classification can branch on these bits, so freeze the operand first.
  return Builder.CreateFreeze(
      Builder.CreateBitCast(Operand, Builder.getInt32Ty()));
}

static Value *emitFPUFloat(IRBuilder<> &Builder, StringRef Assembly,
                           StringRef Constraints, ArrayRef<Value *> Inputs) {
  Type *I32 = Builder.getInt32Ty();
  SmallVector<Type *, 3> InputTypes(Inputs.size(), I32);
  FunctionType *AsmType = FunctionType::get(I32, InputTypes, false);
  // Keep the FPU register lifetimes and command order inside one asm block.
  InlineAsm *Asm =
      InlineAsm::get(AsmType, Assembly, Constraints, /*hasSideEffects=*/true);
  return Builder.CreateBitCast(Builder.CreateCall(AsmType, Asm, Inputs),
                               Builder.getFloatTy());
}

static Value *emitSoftwareFPUFloat(IRBuilder<> &Builder, Module &M,
                                   StringRef Name, Value *LHS, Value *RHS) {
  Type *F32 = Builder.getFloatTy();
  FunctionCallee Helper =
      M.getOrInsertFunction(Name, FunctionType::get(F32, {F32, F32}, false));
  return Builder.CreateCall(Helper, {LHS, RHS});
}

static void replaceFPUFloatResult(Instruction &Add, Value *Hardware,
                                  Value *Software) {
  IRBuilder<> Builder(&Add);
  PHINode *Result = Builder.CreatePHI(Add.getType(), 2, "fpu.add");
  Result->addIncoming(Hardware, cast<Instruction>(Hardware)->getParent());
  Result->addIncoming(Software, cast<Instruction>(Software)->getParent());
  Add.replaceAllUsesWith(Result);
  Add.eraseFromParent();
}

static void lowerInlineFPUAdd(Instruction &Add) {
  IRBuilder<> Builder(&Add);
  Type *F32 = Add.getType();
  Value *LHS = getFPUOperandBits(Builder, Add.getOperand(0));
  Value *RHS = getFPUOperandBits(Builder, Add.getOperand(1));

  // Match the runtime helper: same-sign normals excluding exponent 254
  // keep the result normal and finite for every rounding tie.
  auto InRange = [&](Value *Bits) {
    Value *Exponent = Builder.CreateAnd(Bits, 0x7f800000);
    return Builder.CreateAnd(
        Builder.CreateICmpNE(Exponent, Builder.getInt32(0)),
        Builder.CreateICmpULT(Exponent, Builder.getInt32(0x7f000000)));
  };
  Value *SameSign =
      Builder.CreateICmpSGE(Builder.CreateXor(LHS, RHS), Builder.getInt32(0));
  Value *Supported = Builder.CreateAnd(
      SameSign, Builder.CreateAnd(InRange(LHS), InRange(RHS)));

  Instruction *HardwareTerm, *SoftwareTerm;
  SplitBlockAndInsertIfThenElse(Supported, &Add, &HardwareTerm, &SoftwareTerm);
  Builder.SetInsertPoint(HardwareTerm);
  Value *Hardware =
      emitFPUFloat(Builder, "ADDF $1,$2,RA0,RB0,RA1\n\tMOVF RA1,$0",
                   "=r,r,r,~{memory}", {LHS, RHS});

  Builder.SetInsertPoint(SoftwareTerm);
  Value *Software = emitSoftwareFPUFloat(Builder, *Add.getModule(), "__addsf3",
                                         Builder.CreateBitCast(LHS, F32),
                                         Builder.CreateBitCast(RHS, F32));
  replaceFPUFloatResult(Add, Hardware, Software);
}

static void lowerInlineFPUMulAdd(Instruction &Add, Instruction &Mul) {
  IRBuilder<> Builder(&Add);
  Type *F32 = Add.getType();
  const bool ProductOnLeft = Add.getOperand(0) == &Mul;
  Value *Left = getFPUOperandBits(Builder, Mul.getOperand(0));
  Value *Right = getFPUOperandBits(Builder, Mul.getOperand(1));
  Value *Accumulator =
      getFPUOperandBits(Builder, Add.getOperand(ProductOnLeft ? 1 : 0));

  // Unbiased exponents in [-30, 30] keep the rounded product normal
  // and finite. Matching the product and accumulator signs keeps
  // the subsequent sum in range and excludes cancellation to zero.
  auto InRange = [&](Value *Bits) {
    Value *Exponent = Builder.CreateAnd(Builder.CreateLShr(Bits, 23), 255);
    return Builder.CreateICmpULE(
        Builder.CreateSub(Exponent, Builder.getInt32(97)),
        Builder.getInt32(60));
  };
  Value *Sign = Builder.CreateXor(Builder.CreateXor(Left, Right), Accumulator);
  Value *Fits = Builder.CreateAnd(InRange(Left), InRange(Right));
  Value *Supported =
      Builder.CreateAnd(Builder.CreateICmpSGE(Sign, Builder.getInt32(0)),
                        Builder.CreateAnd(Fits, InRange(Accumulator)));

  Instruction *HardwareTerm, *SoftwareTerm;
  SplitBlockAndInsertIfThenElse(Supported, &Add, &HardwareTerm, &SoftwareTerm);
  Builder.SetInsertPoint(HardwareTerm);
  // MPYF writes a binary32 value into RA1. ADDF consumes that rounded
  // value rather than an unpacked result from a feedback register.
  Value *Hardware =
      emitFPUFloat(Builder,
                   "MOVF $1,RA0\n\tMOVF $2,RB0\n\tMPYF RA0,RB0,RA1\n\t"
                   "MOVF $3,RB0\n\tADDF RA1,RB0,RA2\n\tMOVF RA2,$0",
                   "=r,r,r,r,~{memory}", {Left, Right, Accumulator});

  Builder.SetInsertPoint(SoftwareTerm);
  Module &M = *Add.getModule();
  Value *Product = emitSoftwareFPUFloat(Builder, M, "__mulsf3",
                                        Builder.CreateBitCast(Left, F32),
                                        Builder.CreateBitCast(Right, F32));
  Value *Acc = Builder.CreateBitCast(Accumulator, F32);
  // Preserve the original add operand order for the software NaN rules.
  Value *Software = emitSoftwareFPUFloat(Builder, M, "__addsf3",
                                         ProductOnLeft ? Product : Acc,
                                         ProductOnLeft ? Acc : Product);
  replaceFPUFloatResult(Add, Hardware, Software);
  Mul.eraseFromParent();
}

bool TMS340InlineAdd::runOnFunction(Function &F) {
  if (!usesTMS34082(
          F, TM.getSubtargetImpl(F)->hasFeature(TMS340::FeatureTMS34082)) ||
      F.getDenormalMode(APFloat::IEEEsingle()) != DenormalMode::getIEEE())
    return false;
  SmallVector<Instruction *, 4> Adds;
  for (Instruction &I : instructions(F))
    if (I.getOpcode() == Instruction::FAdd && I.getType()->isFloatTy() &&
        !I.use_empty())
      Adds.push_back(&I);
  for (Instruction *Add : Adds) {
    Instruction *Mul = Add->getPrevNode();
    // A single-use adjacent multiply can stay within the same FPU
    // sequence without taking a value across another instruction.
    if (Mul && Mul->getOpcode() == Instruction::FMul && Mul->hasOneUse() &&
        (Add->getOperand(0) == Mul || Add->getOperand(1) == Mul))
      lowerInlineFPUMulAdd(*Add, *Mul);
    else
      lowerInlineFPUAdd(*Add);
  }
  return !Adds.empty();
}

SDValue
TMS340TargetLowering::LowerCall(CallLoweringInfo &CLI,
                                SmallVectorImpl<SDValue> &InVals) const {
  SelectionDAG &DAG = CLI.DAG;
  const SDLoc &DL = CLI.DL;
  MachineFunction &MF = DAG.getMachineFunction();
  if (CLI.CallConv != CallingConv::C && CLI.CallConv != CallingConv::Fast)
    reportFatalUsageError("TMS340 code generation requires C calls");
  if (CLI.CB && CLI.CB->isMustTailCall())
    reportFatalUsageError("TMS340 code generation does not support musttail");
  CLI.IsTailCall = false;

  unsigned NumWords = countStackArgWords(llvm::map_range(
      CLI.Args, [](const ArgListEntry &Arg) { return Arg.Ty; }));
  if (CLI.Outs.size() != NumWords)
    reportFatalUsageError("unsupported TMS340 argument legalization");
  for (const ISD::OutputArg &Arg : CLI.Outs)
    if (Arg.VT != MVT::i32 || Arg.Flags.isByRef() || Arg.Flags.isNest() ||
        Arg.Flags.isInAlloca() || Arg.Flags.isPreallocated())
      reportFatalUsageError("unsupported TMS340 argument attributes");
  if (!CLI.Ins.empty() && (CLI.Ins.size() != stackArgWords(CLI.RetTy) ||
                           !llvm::all_of(CLI.Ins, [](const ISD::InputArg &Arg) {
                             return Arg.VT == MVT::i32;
                           })))
    reportFatalUsageError(
        "TMS340 code generation requires scalar or void returns");

  const auto *External = dyn_cast<ExternalSymbolSDNode>(CLI.Callee);
  // Wide-multiply expansion can pass the two i64 operands as four
  // already legalized i32 halves. Keep each little-endian pair together.
  bool PreSplitMul = CLI.IsPostTypeLegalization && External &&
                     CLI.Args.size() == 4 &&
                     StringRef(External->getSymbol()) == "__muldi3";
  unsigned ArgStride = PreSplitMul ? 2 : 1;
  Type *OriginalRet = CLI.OrigRetTy;
  unsigned ResultWords =
      OriginalRet->isDoubleTy() ? 2 : OriginalRet->isFloatTy();
  SDValue Chain = DAG.getCALLSEQ_START(CLI.Chain, 0, 0, DL);
  if (ResultWords)
    Chain = DAG.getNode(TMS340ISD::RESERVE_RESULT, DL, MVT::Other, Chain,
                        DAG.getTargetConstant(32 * ResultWords, DL, MVT::i32));
  if (ResultWords || CLI.IsVarArg || !CLI.OutVals.empty()) {
    Chain = DAG.getNode(TMS340ISD::SAVE_PROGRAM_SP, DL, MVT::Other, Chain);
    SDValue ResultDest;
    unsigned FirstWord = NumWords;
    for (unsigned I = CLI.Args.size(); I != 0; I -= ArgStride) {
      Type *Ty = CLI.Args[I - 1].Ty;
      unsigned Words = PreSplitMul ? 2 : stackArgWords(Ty);
      FirstWord -= Words;
      const ISD::ArgFlagsTy &Flags = CLI.Outs[FirstWord].Flags;
      SDValue Arg = CLI.OutVals[FirstWord];
      if (Flags.isSRet()) {
        ResultDest = rotatePointer(DAG, DL, Arg, 3);
        continue;
      }
      if (CLI.IsVarArg && I > CLI.NumFixedArgs &&
          ((Words != 1 && !Ty->isDoubleTy()) || Flags.isByVal()))
        reportFatalUsageError(
            "TMS340 variadic arguments require 32-bit scalars or doubles");
      if (Flags.isByVal()) {
        Chain = pushByValArgument(DAG, DL, Chain, Arg, Flags);
        continue;
      }
      for (SDValue Word : ArrayRef(CLI.OutVals).slice(FirstWord, Words)) {
        if (Ty->isPointerTy())
          Word = rotatePointer(DAG, DL, Word, 3);
        Chain =
            DAG.getNode(TMS340ISD::PUSH_ARGUMENT, DL, MVT::Other, Chain, Word);
      }
    }
    if (ResultDest)
      Chain = DAG.getNode(TMS340ISD::PUSH_ARGUMENT, DL, MVT::Other, Chain,
                          ResultDest);
  }

  MF.getFrameInfo().setHasCalls(true);
  SDValue Target;
  if (const auto *Global = dyn_cast<GlobalAddressSDNode>(CLI.Callee);
      Global && !Global->getOffset() && !Global->getAddressSpace() &&
      isa<Function>(Global->getGlobal())) {
    Target = DAG.getTargetGlobalAddress(Global->getGlobal(), DL, MVT::i32);
  } else if (External) {
    const char *Symbol = External->getSymbol();
    const char *FPUSymbol =
        StringSwitch<const char *>(Symbol)
            .Case("__addsf3", "__tms34082_addsf3")
            .Case("__adddf3", "__tms34082_adddf3")
            .Case("__subsf3", "__tms34082_subsf3")
            .Case("__mulsf3", "__tms34082_mulsf3")
            .Case("__divsf3", "__tms34082_divsf3")
            .Case("__subdf3", "__tms34082_subdf3")
            .Case("__muldf3", "__tms34082_muldf3")
            .Case("__divdf3", "__tms34082_divdf3")
            .Cases({"__lesf2", "__eqsf2", "__nesf2", "__ltsf2"},
                   "__tms34082_lesf2")
            .Cases({"__gesf2", "__gtsf2"}, "__tms34082_gesf2")
            .Cases({"__ledf2", "__eqdf2", "__nedf2", "__ltdf2"},
                   "__tms34082_ledf2")
            .Cases({"__gedf2", "__gtdf2"}, "__tms34082_gedf2")
            .Case("__floatsisf", "__tms34082_floatsisf")
            .Case("__floatsidf", "__tms34082_floatsidf")
            .Case("__fixsfsi", "__tms34082_fixsfsi")
            .Case("__fixdfsi", "__tms34082_fixdfsi")
            .Case("__truncdfsf2", "__tms34082_truncdfsf2")
            .Case("__extendsfdf2", "__tms34082_extendsfdf2")
            .Default(nullptr);
    if (FPUSymbol &&
        usesTMS34082(MF.getFunction(),
                     MF.getSubtarget().hasFeature(TMS340::FeatureTMS34082)))
      Symbol = FPUSymbol;
    Target = DAG.getTargetExternalSymbol(Symbol, MVT::i32);
  } else {
    Target = rotatePointer(DAG, DL, CLI.Callee, 3);
  }
  bool Wide = OriginalRet->isIntegerTy(64);
  const auto *TRI = MF.getSubtarget().getRegisterInfo();
  SDValue Mask =
      DAG.getRegisterMask(Wide ? CSR_TMS340Wide_RegMask
                               : TRI->getCallPreservedMask(MF, CLI.CallConv));
  Chain =
      DAG.getNode(Wide ? TMS340ISD::CALL_WIDE : TMS340ISD::CALL, DL,
                  DAG.getVTList(MVT::Other, MVT::Glue), Chain, Target, Mask);
  if (ResultWords)
    Chain = DAG.getNode(
        TMS340ISD::POP_RESULT, DL, DAG.getVTList(MVT::Other, MVT::Glue), Chain,
        DAG.getTargetConstant(ResultWords, DL, MVT::i32), Chain.getValue(1));
  Chain = DAG.getCALLSEQ_END(Chain, 0, 0, Chain.getValue(1), DL);
  SDValue Glue = Chain.getValue(1);
  for (auto [Index, In] : llvm::enumerate(CLI.Ins)) {
    Register Reg = Index == 0 ? TMS340::A8 : TMS340::A9;
    SDValue Result = DAG.getCopyFromReg(Chain, DL, Reg, MVT::i32, Glue);
    SDValue Value =
        CLI.RetTy->isPointerTy() ? rotatePointer(DAG, DL, Result, 29) : Result;
    InVals.push_back(assertScalarExtension(DAG, DL, Value, In));
    Chain = Result.getValue(1);
    Glue = Result.getValue(2);
  }
  return Chain;
}

const char *TMS340TargetLowering::getTargetNodeName(unsigned Opcode) const {
  switch (Opcode) {
  case TMS340ISD::RET:
    return "TMS340ISD::RET";
  case TMS340ISD::RETI:
    return "TMS340ISD::RETI";
  case TMS340ISD::CALL:
    return "TMS340ISD::CALL";
  case TMS340ISD::CALL_WIDE:
    return "TMS340ISD::CALL_WIDE";
  case TMS340ISD::SAVE_PROGRAM_SP:
    return "TMS340ISD::SAVE_PROGRAM_SP";
  case TMS340ISD::PUSH_ARGUMENT:
    return "TMS340ISD::PUSH_ARGUMENT";
  case TMS340ISD::RESERVE_RESULT:
    return "TMS340ISD::RESERVE_RESULT";
  case TMS340ISD::POP_RESULT:
    return "TMS340ISD::POP_RESULT";
  case TMS340ISD::BR_CC:
    return "TMS340ISD::BR_CC";
  case TMS340ISD::SELECT_CC:
    return "TMS340ISD::SELECT_CC";
  default:
    return nullptr;
  }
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
    if (Feature == "+ti-coff" || Feature == "-tms34082" ||
        (CPU == "tms34020" && Feature == "+tms34082") ||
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

MachineFunctionInfo *TMS340TargetMachine::createMachineFunctionInfo(
    BumpPtrAllocator &Allocator, const Function &F,
    const TargetSubtargetInfo *STI) const {
  return TMS340MachineFunctionInfo::create<TMS340MachineFunctionInfo>(Allocator,
                                                                      F, STI);
}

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

// Arbitrary inline assembly can change the layout. Count fixed NOP padding
// explicitly and leave other inline assembly to the ordinary branch path.
static std::optional<unsigned> countLoopPrefix(const MachineBasicBlock &MBB,
                                               const MachineInstr &End,
                                               const TMS340InstrInfo &TII) {
  unsigned Bytes = 0;
  for (const MachineInstr &MI : MBB) {
    if (&MI == &End)
      return Bytes;
    if (MI.isMetaInstruction())
      continue;
    if (MI.isInlineAsm()) {
      SmallVector<StringRef, 8> Lines;
      StringRef(MI.getOperand(0).getSymbolName()).split(Lines, '\n');
      for (StringRef Line : Lines) {
        Line = Line.trim();
        if (Line.empty())
          continue;
        if (!Line.equals_insensitive("NOP"))
          return std::nullopt;
        Bytes += 2;
      }
      continue;
    }
    unsigned Size = TII.getInstSizeInBytes(MI);
    if (MI.isBranch() || Size == 0)
      return std::nullopt;
    Bytes += Size;
  }
  return std::nullopt;
}

bool TMS340CountedBranch::runOnMachineFunction(MachineFunction &MF) {
  if (skipFunction(MF.getFunction()) || !MF.getRegInfo().tracksLiveness())
    return false;

  const auto &ST = MF.getSubtarget<TMS340Subtarget>();
  const TMS340InstrInfo &TII = *ST.getInstrInfo();
  bool Changed = false;
  for (MachineBasicBlock &MBB : MF) {
    auto Branch = MBB.getLastNonDebugInstr();
    if (Branch == MBB.end() || Branch->getOpcode() != TMS340::CmpWordBranch ||
        Branch->getOperand(0).getMBB() != &MBB ||
        Branch->getOperand(1).getImm() != JumpNE ||
        Branch->getOperand(3).getImm() != 0 || Branch == MBB.begin())
      continue;

    auto Dec = std::prev(Branch);
    while (Dec != MBB.begin() && Dec->isDebugInstr())
      --Dec;
    if (Dec->getOpcode() != TMS340::SUBK || Dec->getOperand(2).getImm() != 1 ||
        Dec->getOperand(0).getReg() != Branch->getOperand(2).getReg())
      continue;

    LivePhysRegs Live(*ST.getRegisterInfo());
    Live.addLiveOuts(MBB);
    if (Live.contains(TMS340::ST))
      continue;

    auto Bytes = countLoopPrefix(MBB, *Dec, TII);
    if (!Bytes || *Bytes > 65532)
      continue;
    unsigned Opcode = *Bytes + 2 <= 62 ? TMS340::DSJS : TMS340::DSJ;
    BuildMI(MBB, Branch, Branch->getDebugLoc(), TII.get(Opcode))
        .add(Dec->getOperand(0))
        .add(Dec->getOperand(1))
        .addMBB(&MBB);
    MBB.erase(Dec);
    MBB.erase(Branch);
    Changed = true;
  }
  return Changed;
}

void TMS340PassConfig::addPreEmitPass2() {
  if (getOptLevel() != CodeGenOptLevel::None)
    addPass(new TMS340CountedBranch());
}

void TMS340PassConfig::addIRPasses() {
  TargetPassConfig::addIRPasses();
  if (InlineTMS34082Add)
    addPass(new TMS340InlineAdd(getTM<TMS340TargetMachine>()));
}

bool TMS340PassConfig::addInstSelector() {
  addPass(new TMS340ISelLegacy(getTM<TMS340TargetMachine>(), getOptLevel()));
  return false;
}

bool TMS340ISel::selectAbsoluteGlobal(SDValue Address, SDValue &Symbol) {
  const auto *Global = dyn_cast<GlobalAddressSDNode>(Address);
  if (!Global || Global->getAddressSpace() ||
      !isa<GlobalVariable>(Global->getGlobal()))
    return false;

  int32_t BitOffset = uint32_t(Global->getOffset()) << 3;
  Symbol = CurDAG->getTargetGlobalAddress(Global->getGlobal(), SDLoc(Address),
                                          MVT::i32, BitOffset);
  return true;
}

bool TMS340ISel::selectFrameSlot(SDValue Address, SDValue &Base) {
  const auto *FI = dyn_cast<FrameIndexSDNode>(Address);
  if (!FI)
    return false;
  Base = CurDAG->getTargetFrameIndex(FI->getIndex(), MVT::i32);
  return true;
}

bool TMS340ISel::selectNativeOffset(SDValue Address, SDValue &Base,
                                    SDValue &Offset) {
  if (Address.getOpcode() != ISD::PTRADD || !Address->getFlags().hasInBounds())
    return false;
  const auto *Bytes = dyn_cast<ConstantSDNode>(Address.getOperand(1));
  if (!Bytes || !isInt<13>(Bytes->getSExtValue()))
    return false;

  // Inbounds byte-layout accesses cannot wrap the 29-bit byte address.
  // Within the object, the displacement is linear in native bit addresses.
  SDLoc DL(Address);
  SDValue ByteBase = Address.getOperand(0);
  Base = getNativeAddress(ByteBase);
  if (!Base)
    Base = SDValue(
        CurDAG->getMachineNode(TMS340::RLri, DL, MVT::i32, ByteBase,
                               CurDAG->getTargetConstant(3, DL, MVT::i32)),
        0);
  Offset = CurDAG->getTargetConstant(Bytes->getAPIntValue() << 3, DL, MVT::i32);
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
  SDLoc DL(Node);
  switch (Node->getOpcode()) {
  case ISD::INTRINSIC_VOID:
    if (Node->getConstantOperandVal(1) == Intrinsic::tms340_graphics_sync) {
      if (!CurDAG->getSubtarget().hasFeature(TMS340::FeatureTMS34020))
        reportFatalUsageError("TMS340 graphics wait requires TMS34020");
      CurDAG->SelectNodeTo(Node, TMS340::MWAIT, MVT::Other,
                           Node->getOperand(0));
      return;
    }
    break;
  case ISD::INTRINSIC_W_CHAIN:
    if (Node->getConstantOperandVal(1) == Intrinsic::tms340_pixel_load) {
      // Keep the volatile-like chain without marking PIXT as a store.
      CurDAG->SelectNodeTo(Node, TMS340::PIXTmr, MVT::i32, MVT::Other,
                           {Node->getOperand(2), Node->getOperand(0)});
      return;
    }
    break;
  case ISD::LOAD:
  case ISD::STORE: {
    auto *Mem = cast<LSBaseSDNode>(Node);
    if (Mem->getAddressSpace() || Mem->getMemoryVT() != MVT::i32)
      break;
    if (Mem->getAddressingMode() == ISD::POST_INC && isa<LoadSDNode>(Node)) {
      MachineMemOperand *MMO = Mem->getMemOperand();
      SDNode *Selected = CurDAG->SelectNodeTo(
          Node, TMS340::MOVEmpr, Node->getVTList(),
          {Mem->getBasePtr(), CurDAG->getTargetConstant(1, DL, MVT::i32),
           Mem->getChain()});
      CurDAG->setNodeMemRefs(cast<MachineSDNode>(Selected), {MMO});
      return;
    }
    if (Mem->getAddressingMode() != ISD::UNINDEXED)
      break;
    SDValue Base, Offset;
    if (!selectNativeOffset(Mem->getBasePtr(), Base, Offset))
      Base = getNativeAddress(Mem->getBasePtr());
    if (!Base)
      break;
    MachineMemOperand *MMO = Mem->getMemOperand();
    SmallVector<SDValue, 5> Ops{Base};
    const bool IsStore = isa<StoreSDNode>(Node);
    if (IsStore)
      Ops.push_back(cast<StoreSDNode>(Node)->getValue());
    if (Offset)
      Ops.push_back(Offset);
    Ops.push_back(CurDAG->getTargetConstant(1, DL, MVT::i32));
    Ops.push_back(Mem->getChain());
    SDNode *Selected;
    if (IsStore)
      Selected = CurDAG->SelectNodeTo(
          Node, Offset ? TMS340::MOVErmo : TMS340::MOVErm, MVT::Other, Ops);
    else
      Selected =
          CurDAG->SelectNodeTo(Node, Offset ? TMS340::MOVEmor : TMS340::MOVEmr,
                               MVT::i32, MVT::Other, Ops);
    CurDAG->setNodeMemRefs(cast<MachineSDNode>(Selected), {MMO});
    return;
  }
  case ISD::GlobalAddress: {
    auto *Global = cast<GlobalAddressSDNode>(Node);
    int32_t BitOffset = uint32_t(Global->getOffset()) << 3;
    SDValue Symbol = CurDAG->getTargetGlobalAddress(Global->getGlobal(), DL,
                                                    MVT::i32, BitOffset);
    SDValue Native(CurDAG->getMachineNode(TMS340::MOVIL, DL, MVT::i32, Symbol),
                   0);
    CurDAG->SelectNodeTo(Node, TMS340::RLri, MVT::i32, Native,
                         CurDAG->getTargetConstant(29, DL, MVT::i32));
    return;
  }
  case ISD::FrameIndex: {
    int Index = cast<FrameIndexSDNode>(Node)->getIndex();
    SDValue FI = CurDAG->getTargetFrameIndex(Index, MVT::i32);
    SDValue Native(
        CurDAG->getMachineNode(TMS340::NativeFrameAddress, DL, MVT::i32, FI),
        0);
    CurDAG->SelectNodeTo(Node, TMS340::RLri, MVT::i32, Native,
                         CurDAG->getTargetConstant(29, DL, MVT::i32));
    return;
  }
  case TMS340ISD::BR_CC:
  case TMS340ISD::SELECT_CC: {
    bool IsBranch = Node->getOpcode() == TMS340ISD::BR_CC;
    unsigned RHSIndex = IsBranch ? 3 : 4;
    SmallVector<SDValue, 5> Ops(Node->op_begin(), Node->op_end());
    unsigned Opcode = IsBranch ? TMS340::CmpRegBranch : TMS340::CmpRegSelect;
    if (auto *Imm = dyn_cast<ConstantSDNode>(Ops[RHSIndex])) {
      if (isInt<16>(Imm->getSExtValue()))
        Opcode = IsBranch ? TMS340::CmpWordBranch : TMS340::CmpWordSelect;
      else
        Opcode = IsBranch ? TMS340::CmpLongBranch : TMS340::CmpLongSelect;
      Ops[RHSIndex] = CurDAG->getTargetConstant(Imm->getAPIntValue(),
                                                SDLoc(Node), MVT::i32);
    }
    CurDAG->SelectNodeTo(Node, Opcode, Node->getValueType(0), Ops);
    return;
  }
  case ISD::BR:
    CurDAG->SelectNodeTo(Node, TMS340::JRUC, MVT::Other, Node->getOperand(1),
                         Node->getOperand(0));
    return;
  default:
    break;
  }
  SelectCode(Node);
}

char TMS340CountedBranch::ID = 0;
INITIALIZE_PASS(TMS340CountedBranch, "tms340-counted-branch",
                "TMS340 counted loop branches", false, false)

char TMS340InlineAdd::ID = 0;
INITIALIZE_PASS(TMS340InlineAdd, "tms340-inline-add",
                "Lower TMS34082 float adds", false, false)

char TMS340ISelLegacy::ID = 0;

INITIALIZE_PASS(TMS340ISelLegacy, DEBUG_TYPE,
                "TMS340 DAG instruction selection", false, false)

extern "C" LLVM_ABI LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340Target() {
  RegisterTargetMachine<TMS340TargetMachine> X(getTheTMS340Target());
  PassRegistry &PR = *PassRegistry::getPassRegistry();
  initializeTMS340ISelLegacyPass(PR);
  initializeTMS340CountedBranchPass(PR);
  initializeTMS340InlineAddPass(PR);
  initializeTMS340AsmPrinterPass(PR);
}

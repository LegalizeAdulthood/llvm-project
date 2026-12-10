//===-- TMS340FrameLowering.cpp - TMS340 stack frames
//----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TMS340FrameLowering.h"
#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "llvm/ADT/BitVector.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineInstrBuilder.h"
#include "llvm/CodeGen/RegisterScavenging.h"
#include "llvm/CodeGen/TargetInstrInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/Function.h"
#include "llvm/Support/ErrorHandling.h"
#include "llvm/Support/MathExtras.h"
#include <iterator>

using namespace llvm;

MachineBasicBlock::iterator TMS340FrameLowering::eliminateCallFramePseudoInstr(
    MachineFunction &, MachineBasicBlock &MBB,
    MachineBasicBlock::iterator MI) const {
  return MBB.erase(MI);
}

bool TMS340FrameLowering::hasFPImpl(const MachineFunction &MF) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  for (int FI = MFI.getObjectIndexBegin(); FI < MFI.getObjectIndexEnd(); ++FI)
    if (MFI.getStackID(FI) == TargetStackID::Default &&
        !MFI.isDeadObjectIndex(FI))
      return true;
  return false;
}

bool TMS340FrameLowering::isInterrupt(const MachineFunction &MF) {
  return MF.getFunction().hasFnAttribute("tms340-interrupt");
}

bool TMS340FrameLowering::savesProgramStackPointer(const Function &F) {
  const Type *Result = F.getReturnType();
  return F.isVarArg() || !F.arg_empty() || Result->isFloatTy() ||
         Result->isDoubleTy();
}

void TMS340FrameLowering::determineCalleeSaves(MachineFunction &MF,
                                               BitVector &SavedRegs,
                                               RegScavenger *RS) const {
  if (isInterrupt(MF)) {
    // The interrupt frame saves both complete register banks.
    SavedRegs.resize(MF.getSubtarget().getRegisterInfo()->getNumRegs());
    return;
  }
  TargetFrameLowering::determineCalleeSaves(MF, SavedRegs, RS);
  // The return handles both stack pointers independently of CSR spills.
  SavedRegs.reset(TMS340::SP);
  SavedRegs.reset(TMS340::B15);
  SavedRegs.reset(TMS340::A14);
  SavedRegs.reset(TMS340::Field1);
  if (hasFP(MF))
    SavedRegs.set(TMS340::A13);
}

bool TMS340FrameLowering::assignCalleeSavedSpillSlots(
    MachineFunction &MF, const TargetRegisterInfo *,
    std::vector<CalleeSavedInfo> &CSI) const {
  MachineFrameInfo &MFI = MF.getFrameInfo();
  int64_t Offset = -4;
  for (CalleeSavedInfo &Save : CSI) {
    // System-stack offsets are relative to the SP at function entry.
    int FI = MFI.CreateFixedSpillStackObject(4, Offset);
    MFI.setStackID(FI, TargetStackID::NoAlloc);
    Save.setFrameIdx(FI);
    Offset -= 4;
  }
  return true;
}

bool TMS340FrameLowering::spillCalleeSavedRegisters(
    MachineBasicBlock &MBB, MachineBasicBlock::iterator Where,
    ArrayRef<CalleeSavedInfo> CSI, const TargetRegisterInfo *) const {
  MachineFunction &MF = *MBB.getParent();
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  const TargetRegisterInfo &TRI = *MF.getSubtarget().getRegisterInfo();
  for (const CalleeSavedInfo &Save : CSI) {
    // The stack pointer is shared, but MOVE encodes the file of its base.
    const MCRegister SP =
        TRI.getEncodingValue(Save.getReg()) & 16 ? TMS340::B15 : TMS340::SP;
    auto *MMO = MF.getMachineMemOperand(
        MachinePointerInfo::getFixedStack(MF, Save.getFrameIdx()),
        MachineMemOperand::MOStore, 4, Align(4));
    BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::MOVErmd), SP)
        .addReg(Save.getReg())
        .addReg(SP)
        .addImm(1)
        .addMemOperand(MMO)
        .setMIFlag(MachineInstr::FrameSetup);
  }
  return true;
}

bool TMS340FrameLowering::restoreCalleeSavedRegisters(
    MachineBasicBlock &MBB, MachineBasicBlock::iterator Where,
    MutableArrayRef<CalleeSavedInfo> CSI, const TargetRegisterInfo *) const {
  MachineFunction &MF = *MBB.getParent();
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  const TargetRegisterInfo &TRI = *MF.getSubtarget().getRegisterInfo();
  for (const CalleeSavedInfo &Save : reverse(CSI)) {
    const MCRegister SP =
        TRI.getEncodingValue(Save.getReg()) & 16 ? TMS340::B15 : TMS340::SP;
    auto *MMO = MF.getMachineMemOperand(
        MachinePointerInfo::getFixedStack(MF, Save.getFrameIdx()),
        MachineMemOperand::MOLoad, 4, Align(4));
    BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::MOVEmpr), Save.getReg())
        .addDef(SP)
        .addReg(SP)
        .addImm(1)
        .addMemOperand(MMO)
        .setMIFlag(MachineInstr::FrameDestroy);
  }
  return true;
}

void TMS340FrameLowering::processFunctionBeforeFrameFinalized(
    MachineFunction &MF, RegScavenger *RS) const {
  MachineFrameInfo &MFI = MF.getFrameInfo();
  // Estimate includes incoming slots and register spills. Keep the emergency
  // slot at the start of the local frame, within reach of A13.
  if (MFI.estimateStackSize(MF) >= 4096)
    RS->addScavengingFrameIndex(MFI.CreateSpillStackObject(4, Align(4)));
}

static void emitInterruptRegisterTransfer(MachineBasicBlock &MBB,
                                          MachineBasicBlock::iterator Where,
                                          MCRegister SP, unsigned Opcode) {
  const TargetSubtargetInfo &STI = MBB.getParent()->getSubtarget();
  const TargetRegisterInfo &TRI = *STI.getRegisterInfo();
  const bool Save = Opcode == TMS340::MMTM;
  // MMTM masks are reversed relative to MMFM. Omit the shared SP.
  MachineInstrBuilder Transfer =
      BuildMI(MBB, Where, DebugLoc(), STI.getInstrInfo()->get(Opcode), SP)
          .addReg(SP)
          .addImm(Save ? 0xfffe : 0x7fff)
          .setMIFlag(Save ? MachineInstr::FrameSetup
                          : MachineInstr::FrameDestroy);
  for (MCPhysReg Reg : *TRI.getRegClass(TMS340::GR32RegClassID)) {
    const unsigned Encoding = TRI.getEncodingValue(Reg);
    if ((Encoding & 15) == 15 ||
        (Encoding & 16) != (TRI.getEncodingValue(SP) & 16))
      continue;
    if (Save)
      MBB.addLiveIn(Reg);
    Transfer.addReg(Reg, Save ? RegState::Implicit : RegState::ImplicitDefine);
  }
}

void TMS340FrameLowering::emitPrologue(MachineFunction &MF,
                                       MachineBasicBlock &MBB) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  if (MFI.hasVarSizedObjects())
    reportFatalUsageError(
        "TMS340 does not support dynamic program-stack allocation");
  if (MFI.getMaxAlign() > Align(4) || MFI.getStackSize() > UINT32_MAX / 8)
    reportFatalUsageError("unsupported TMS340 program-stack layout");
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  auto Where = MBB.begin();
  if (isInterrupt(MF)) {
    emitInterruptRegisterTransfer(MBB, Where, TMS340::SP, TMS340::MMTM);
    emitInterruptRegisterTransfer(MBB, Where, TMS340::B15, TMS340::MMTM);
    MBB.sortUniqueLiveIns();
    BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::SETF))
        .addImm(32)
        .addImm(0)
        .addImm(1)
        .addReg(TMS340::Field1, RegState::ImplicitDefine)
        .setMIFlag(MachineInstr::FrameSetup);
  }
  if (!hasFP(MF))
    return;

  Where = MBB.begin();
  while (Where != MBB.end() && Where->getFlag(MachineInstr::FrameSetup))
    ++Where;
  BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::MOVErr), TMS340::A13)
      .addReg(TMS340::A14)
      .setMIFlag(MachineInstr::FrameSetup);
  uint64_t Bits = MFI.getStackSize() * 8;
  if (Bits)
    BuildMI(MBB, Where, DebugLoc(),
            TII.get(Bits <= INT16_MAX ? TMS340::ADDIW : TMS340::ADDIL),
            TMS340::A14)
        .addReg(TMS340::A14)
        .addImm(static_cast<int32_t>(Bits))
        .setMIFlag(MachineInstr::FrameSetup);
}

void TMS340FrameLowering::emitEpilogue(MachineFunction &MF,
                                       MachineBasicBlock &MBB) const {
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  const TargetInstrInfo &TII = *MF.getSubtarget().getInstrInfo();
  auto Where = MBB.getFirstTerminator();
  if (isInterrupt(MF)) {
    emitInterruptRegisterTransfer(MBB, Where, TMS340::B15, TMS340::MMFM);
    emitInterruptRegisterTransfer(MBB, Where, TMS340::SP, TMS340::MMFM);
    return;
  }
  while (Where != MBB.begin() &&
         std::prev(Where)->getFlag(MachineInstr::FrameDestroy))
    --Where;
  const Function &F = MF.getFunction();
  Type *RetTy = F.getReturnType();
  unsigned ResultWords = RetTy->isDoubleTy() ? 2 : RetTy->isFloatTy();
  if (savesProgramStackPointer(F)) {
    // Before the CSR restores, SP points below the saves, return PC, and
    // saved incoming program-stack pointer, in that order.
    unsigned SavedSTKOffset = 32 * (MFI.getCalleeSavedInfo().size() + 1);
    BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::MOVEmor), TMS340::A14)
        .addReg(TMS340::SP)
        .addImm(SavedSTKOffset)
        .addImm(1)
        .setMIFlag(MachineInstr::FrameDestroy);
    // Store the result below the restored STK, before restoring the CSRs.
    for (unsigned I = 0; I != ResultWords; ++I)
      BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::MOVErmo))
          .addReg(TMS340::A14)
          .addReg(I == 0 ? TMS340::A8 : TMS340::A9)
          .addImm(-32 * static_cast<int>(ResultWords - I))
          .addImm(1)
          .setMIFlag(MachineInstr::FrameDestroy);
  } else if (MFI.getStackSize()) {
    BuildMI(MBB, Where, DebugLoc(), TII.get(TMS340::MOVErr), TMS340::A14)
        .addReg(TMS340::A13)
        .setMIFlag(MachineInstr::FrameDestroy);
  }
}

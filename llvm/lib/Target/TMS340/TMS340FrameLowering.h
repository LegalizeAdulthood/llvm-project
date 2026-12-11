//===-- TMS340FrameLowering.h - TMS340 stack frames ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIB_TARGET_TMS340_TMS340FRAMELOWERING_H
#define LLVM_LIB_TARGET_TMS340_TMS340FRAMELOWERING_H

#include "llvm/CodeGen/TargetFrameLowering.h"

namespace llvm {

class TMS340FrameLowering : public TargetFrameLowering {
public:
  TMS340FrameLowering() : TargetFrameLowering(StackGrowsUp, Align(4), 0) {}

  static bool isInterrupt(const MachineFunction &MF);
  static bool savesProgramStackPointer(const Function &F);
  void emitPrologue(MachineFunction &MF, MachineBasicBlock &MBB) const override;
  void emitEpilogue(MachineFunction &MF, MachineBasicBlock &MBB) const override;
  MachineBasicBlock::iterator
  eliminateCallFramePseudoInstr(MachineFunction &MF, MachineBasicBlock &MBB,
                                MachineBasicBlock::iterator MI) const override;
  bool allocateScavengingFrameIndexesNearIncomingSP(
      const MachineFunction &) const override {
    return true;
  }
  void processFunctionBeforeFrameFinalized(MachineFunction &MF,
                                           RegScavenger *RS) const override;
  void determineCalleeSaves(MachineFunction &MF, BitVector &SavedRegs,
                            RegScavenger *RS) const override;
  bool
  assignCalleeSavedSpillSlots(MachineFunction &MF, const TargetRegisterInfo *,
                              std::vector<CalleeSavedInfo> &CSI) const override;
  bool spillCalleeSavedRegisters(MachineBasicBlock &MBB,
                                 MachineBasicBlock::iterator Where,
                                 ArrayRef<CalleeSavedInfo> CSI,
                                 const TargetRegisterInfo *) const override;
  bool restoreCalleeSavedRegisters(MachineBasicBlock &MBB,
                                   MachineBasicBlock::iterator Where,
                                   MutableArrayRef<CalleeSavedInfo> CSI,
                                   const TargetRegisterInfo *) const override;

protected:
  bool hasFPImpl(const MachineFunction &MF) const override;
};

} // namespace llvm

#endif

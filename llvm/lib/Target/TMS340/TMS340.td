//===-- TMS340.td - TMS340 instruction descriptions------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

include "llvm/Target/Target.td"

def TMS340InstrInfo : InstrInfo;

def TMS340 : Target {
  let InstructionSet = TMS340InstrInfo;
}

def FeatureTICOFF
    : SubtargetFeature<"ti-coff", "UseTICOFF", "true",
                       "Emit TI TMS340 COFF object files">;

def FeatureTMS34020
    : SubtargetFeature<"tms34020", "HasTMS34020", "true",
                       "Enable TMS34020 instructions">;
def FeatureTMS34082
    : SubtargetFeature<"tms34082", "HasTMS34082", "true",
                       "Enable the TMS34082 floating-point runtime">;

def HasTMS34020
    : Predicate<"MF->getSubtarget().hasFeature(TMS340::FeatureTMS34020)">,
      AssemblerPredicate<(all_of FeatureTMS34020), "TMS34020">;

def NoTMS34020
    : Predicate<"!MF->getSubtarget().hasFeature(TMS340::FeatureTMS34020)">,
      AssemblerPredicate<(all_of (not FeatureTMS34020)), "TMS34010">;

def : Processor<"tms34010", NoItineraries, [FeatureTICOFF]>;
def : Processor<"tms34020", NoItineraries, [FeatureTMS34020, FeatureTICOFF]>;

class TMS340Reg<string Name, bits<5> Encoding> : Register<Name> {
  let Namespace = "TMS340";
  let HWEncoding{4-0} = Encoding;
}

foreach I = 0-14 in {
  def A#I : TMS340Reg<"A"#I, I>;
  def B#I : TMS340Reg<"B"#I, !add(I, 16)>;
}

def B15 : TMS340Reg<"B15", 31>;

// Track the arithmetic condition bits in ST separately from allocatable GPRs.
def ST : Register<"ST"> {
  let Namespace = "TMS340";
}

// FS and FE move together for each field. ST above tracks arithmetic flags.
let Namespace = "TMS340" in {
  def Field0 : Register<"F0">;
  def Field1 : Register<"F1">;
}

// Both encodings refer to the stack pointer. Keep them distinct in MC
// instructions so disassembling and reassembling preserves the bank bit.
def SP : TMS340Reg<"SP", 15> {
  let Aliases = [B15];
}
// Keep the register class in encoding order for the MC decoder.
def GR32 : RegisterClass<"TMS340", [i32], 32,
                        (add (sequence "A%u", 0, 14), SP,
                             (sequence "B%u", 0, 15))>;

def StatusRegs : RegisterClass<"TMS340", [i32], 32, (add ST, Field0)> {
  let isAllocatable = 0;
}

def GR32Odd : RegisterClass<"TMS340", [i32], 32,
                           (add A1, A3, A5, A7, A9, A11)>;

def CSR_TMS340 : CalleeSavedRegs<
    (add (sequence "A%u", 0, 7), (sequence "A%u", 9, 14),
         (sequence "B%u", 0, 14), SP, Field1)>;
def CSR_TMS340Wide : CalleeSavedRegs<(sub CSR_TMS340, A9)>;

def TMS340Ret : SDNode<"TMS340ISD::RET",
                      SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>,
                      [SDNPHasChain, SDNPOptInGlue, SDNPVariadic]>;

def TMS340RetI : SDNode<"TMS340ISD::RETI", SDTypeProfile<0, 0, []>,
                       [SDNPHasChain]>;

def TMS340Call : SDNode<"TMS340ISD::CALL",
                       SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>,
                       [SDNPHasChain, SDNPOutGlue, SDNPVariadic, SDNPMayStore]>;
def TMS340CallWide : SDNode<"TMS340ISD::CALL_WIDE",
                           SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>,
                           [SDNPHasChain, SDNPOutGlue, SDNPVariadic,
                            SDNPMayStore]>;
def TMS340CallSeqStart : SDNode<"ISD::CALLSEQ_START",
                               SDCallSeqStart<[SDTCisVT<0, i32>, SDTCisVT<1, i32>]>,
                               [SDNPHasChain, SDNPOutGlue]>;
def TMS340CallSeqEnd : SDNode<"ISD::CALLSEQ_END",
                             SDCallSeqEnd<[SDTCisVT<0, i32>, SDTCisVT<1, i32>]>,
                             [SDNPHasChain, SDNPOptInGlue, SDNPOutGlue]>;
def TMS340SaveProgramSP : SDNode<"TMS340ISD::SAVE_PROGRAM_SP",
                               SDTypeProfile<0, 0, []>,
                               [SDNPHasChain, SDNPMayStore]>;
def TMS340PushArgument : SDNode<"TMS340ISD::PUSH_ARGUMENT",
                               SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>,
                               [SDNPHasChain, SDNPMayStore]>;

def TMS340ReserveResult : SDNode<"TMS340ISD::RESERVE_RESULT",
                                SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>,
                                [SDNPHasChain]>;
def TMS340PopResult : SDNode<"TMS340ISD::POP_RESULT",
                            SDTypeProfile<0, 1, [SDTCisVT<0, i32>]>,
                            [SDNPHasChain, SDNPInGlue, SDNPOutGlue, SDNPMayLoad]>;

let Namespace = "TMS340", isPseudo = 1, isCodeGenOnly = 1, Size = 2,
    OutOperandList = (outs), mayStore = 1, mayLoad = 0, hasSideEffects = 1 in {
  def SaveProgramSP : Instruction {
    let InOperandList = (ins);
    let Uses = [SP, A14, Field1];
    let Defs = [SP];
    let Pattern = [(TMS340SaveProgramSP)];
  }

  def PushArgument : Instruction {
    let InOperandList = (ins GR32:$value);
    let Uses = [A14, Field1];
    let Defs = [A14];
    let Pattern = [(TMS340PushArgument GR32:$value)];
  }
}

let Namespace = "TMS340", isPseudo = 1, isCodeGenOnly = 1,
    Uses = [A14], Defs = [A14, ST], hasSideEffects = 1, mayStore = 0 in {
  def ReserveResult : Instruction {
    let Size = 4;
    let OutOperandList = (outs);
    let InOperandList = (ins i32imm:$bits);
    let mayLoad = 0;
    let Pattern = [(TMS340ReserveResult timm:$bits)];
  }

  def PopResult : Instruction {
    let Size = 4;
    let OutOperandList = (outs);
    let InOperandList = (ins i32imm:$words);
    let Uses = [A14, Field1];
    let Defs = [A14, A8, A9, ST];
    let mayLoad = 1;
    let Pattern = [(TMS340PopResult timm:$words)];
  }
}

// The stack adjustments are in the argument pushes and the callee epilogue.
// The markers keep independent SelectionDAG libcalls from sharing pushes.
let Namespace = "TMS340", isPseudo = 1, isCodeGenOnly = 1,
    OutOperandList = (outs), InOperandList = (ins i32imm:$in, i32imm:$out),
    hasSideEffects = 1, mayLoad = 0, mayStore = 0 in {
  def CallSeqStart : Instruction {
    let Pattern = [(TMS340CallSeqStart timm:$in, timm:$out)];
  }
  def CallSeqEnd : Instruction {
    let Pattern = [(TMS340CallSeqEnd timm:$in, timm:$out)];
  }
}

defm : RemapAllTargetPseudoPointerOperands<GR32>;

def CompactImm : Operand<i32> {
  let DecoderMethod = "decodeCompactImmediate";
}

class CompactImmInst<bits<6> Opcode, string Mnemonic, dag Outs, dag Ins>
    : Instruction {
  bits<16> Inst;
  bits<5> dst;
  bits<5> imm;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = Outs;
  let InOperandList = Ins;
  let AsmString = Mnemonic#"\t$imm, $dst";
  let mayLoad = 0;
  let mayStore = 0;

  let Inst{15-10} = Opcode;
  let Inst{9-5} = imm;
  let Inst{4-0} = dst;
}

def MOVK : CompactImmInst<0b000110, "MOVK", (outs GR32:$dst),
                          (ins CompactImm:$imm)> {
  let hasSideEffects = 0;
}

class CompactArithInst<bits<6> Opcode, string Mnemonic,
                       Operand Imm = CompactImm>
    : CompactImmInst<Opcode, Mnemonic, (outs GR32:$dst),
                     (ins GR32:$oldDst, Imm:$imm)> {
  let Constraints = "$oldDst = $dst";
  let hasSideEffects = 1; // Updates status flags.
}

def CMPK : CompactImmInst<0b001101, "CMPK", (outs),
                           (ins GR32:$dst, CompactImm:$imm)> {
  let Predicates = [HasTMS34020];
  let hasSideEffects = 1; // Updates status flags.
  let Defs = [ST];
}

def ADDK : CompactArithInst<0b000100, "ADDK">;
def AddKImm : ImmLeaf<i32, [{ return Imm >= 1 && Imm <= 32; }]>;
def : Pat<(add i32:$src, AddKImm:$imm), (ADDK $src, (i32 imm:$imm))>;
def SUBK : CompactArithInst<0b000101, "SUBK">;
def : Pat<(sub i32:$src, AddKImm:$imm), (SUBK $src, (i32 imm:$imm))>;

// SelectionDAG canonicalizes subtraction of a constant into addition.
def NegateKImm : SDNodeXForm<imm, [{
  return CurDAG->getTargetConstant(-N->getAPIntValue(), SDLoc(N), MVT::i32);
}]>;
def NegativeKImm : ImmLeaf<i32, [{ return Imm >= -32 && Imm <= -1; }]>;
def : Pat<(add i32:$src, NegativeKImm:$imm),
          (SUBK $src, (NegateKImm imm:$imm))>;
def : Pat<(ptradd i32:$src, AddKImm:$imm), (ADDK $src, (i32 imm:$imm))>;
def : Pat<(ptradd i32:$src, NegativeKImm:$imm),
          (SUBK $src, (NegateKImm imm:$imm))>;

def ComplementedBitIndex : Operand<i32> {
  let EncoderMethod = "encodeComplementedImmediate";
  let DecoderMethod = "decodeComplementedBitIndex";
}

def BTSTri : CompactImmInst<0b000111, "BTST", (outs),
                            (ins GR32:$dst, ComplementedBitIndex:$imm)> {
  let hasSideEffects = 1; // Updates Z.
}

def NegatedShiftCount : Operand<i32> {
  let EncoderMethod = "encodeNegatedShiftCount";
  let DecoderMethod = "decodeNegatedShiftCount";
}

def SLAri : CompactArithInst<0b001000, "SLA", i32imm>;
def SLLri : CompactArithInst<0b001001, "SLL", i32imm>;
def SRAri : CompactArithInst<0b001010, "SRA", NegatedShiftCount>;
def SRLri : CompactArithInst<0b001011, "SRL", NegatedShiftCount>;
def : Pat<(shl GR32:$src, AddKImm:$imm), (SLLri $src, (i32 imm:$imm))>;
def : Pat<(sra GR32:$src, AddKImm:$imm), (SRAri $src, (i32 imm:$imm))>;
def : Pat<(srl GR32:$src, AddKImm:$imm), (SRLri $src, (i32 imm:$imm))>;

def RLri : CompactArithInst<0b001100, "RL", i32imm>;
def : Pat<(rotl GR32:$src, AddKImm:$imm), (RLri $src, (i32 imm:$imm))>;

def MoveDstReg : RegisterOperand<GR32> {
  let EncoderMethod = "encodeMoveDst";
}

def MOVErr : Instruction {
  bits<16> Inst;
  bits<5> src;
  bits<5> dst;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs MoveDstReg:$dst);
  let InOperandList = (ins GR32:$src);
  let AsmString = "MOVE\t$src, $dst";
  let DecoderMethod = "decodeMoveRegisters";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1; // Updates status flags.
  let Defs = [ST];

  let Inst{15-10} = 0b010011;
  let Inst{9} = dst{4}; // M: source and destination are in different files.
  let Inst{8-5} = src{3-0};
  let Inst{4} = src{4}; // R: source register file.
  let Inst{3-0} = dst{3-0};
}

class UnaryArith<bits<11> Opcode, string Mnemonic> : Instruction {
  bits<16> Inst;
  bits<5> dst;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs GR32:$dst);
  let InOperandList = (ins GR32:$oldDst);
  let Constraints = "$oldDst = $dst";
  let AsmString = Mnemonic#"\t$dst";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1; // Updates status flags.

  let Inst{15-5} = Opcode;
  let Inst{4-0} = dst;
}

def ABS : UnaryArith<0x01c, "ABS">;
def NEG : UnaryArith<0x01d, "NEG">;
def : Pat<(sub 0, GR32:$src), (NEG $src)>;
def NEGB : UnaryArith<0x01e, "NEGB">;
def NOT : UnaryArith<0x01f, "NOT">;

class SameFileRRBase<bits<7> Opcode, string Mnemonic, dag Outs, dag Ins,
                     int Bytes> : Instruction {
  bits<16> RegWord;
  bits<5> dst;
  bits<4> src;

  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = Outs;
  let InOperandList = Ins;
  let AsmString = Mnemonic#"\t$src, $dst";
  let DecoderMethod = "decodeSameFileRegisters<false>";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1; // Updates status flags.
  let Defs = [ST];

  let RegWord{15-9} = Opcode;
  let RegWord{8-5} = src;
  let RegWord{4-0} = dst; // Includes the shared register file bit.
}

class SameFileRR<bits<7> Opcode, string Mnemonic, dag Outs, dag Ins>
    : SameFileRRBase<Opcode, Mnemonic, Outs, Ins, 2> {
  bits<16> Inst = RegWord;
}

class ArithRR<bits<7> Opcode, string Mnemonic>
    : SameFileRR<Opcode, Mnemonic, (outs GR32:$dst),
                 (ins GR32:$oldDst, GR32:$src)> {
  let Constraints = "$oldDst = $dst";
  let DecoderMethod = "decodeSameFileRegisters<true>";
}

def ADDrr : ArithRR<0b0100000, "ADD">;
def : Pat<(add GR32:$lhs, GR32:$rhs), (ADDrr $lhs, $rhs)>;
def : Pat<(ptradd i32:$ptr, i32:$offset), (ADDrr $ptr, $offset)>;
def ADDCrr : ArithRR<0b0100001, "ADDC">;
def SUBrr : ArithRR<0b0100010, "SUB">;
def : Pat<(sub GR32:$lhs, GR32:$rhs), (SUBrr $lhs, $rhs)>;
def SUBBrr : ArithRR<0b0100011, "SUBB">;
def CMPrr : SameFileRR<0b0100100, "CMP", (outs),
                      (ins GR32:$dst, GR32:$src)>;

def BTSTrr : SameFileRR<0b0100101, "BTST", (outs),
                       (ins GR32:$dst, GR32:$src)>;

def ANDrr : ArithRR<0b0101000, "AND">;
def : Pat<(and GR32:$lhs, GR32:$rhs), (ANDrr $lhs, $rhs)>;
def ANDNrr : ArithRR<0b0101001, "ANDN">;
def ORrr : ArithRR<0b0101010, "OR">;
def : Pat<(or GR32:$lhs, GR32:$rhs), (ORrr $lhs, $rhs)>;
def XORrr : ArithRR<0b0101011, "XOR">;
def : Pat<(xor GR32:$lhs, GR32:$rhs), (XORrr $lhs, $rhs)>;

// An even destination reads and writes a dividend/quotient-remainder pair.
def DIVSrr : ArithRR<0b0101100, "DIVS">;
def DIVUrr : ArithRR<0b0101101, "DIVU">;

// Even destinations additionally write the next register in the same file.
def MPYSrr : ArithRR<0b0101110, "MPYS"> {
  let Uses = [Field1];
}
def MPYUrr : ArithRR<0b0101111, "MPYU">;

class OddArith<list<Register> Read> : Instruction {
  let Namespace = "TMS340";
  let isPseudo = 1;
  let isCodeGenOnly = 1;
  let Size = 2;
  let OutOperandList = (outs GR32Odd:$dst);
  let InOperandList = (ins GR32Odd:$oldDst, GR32:$src);
  let Constraints = "$oldDst = $dst";
  let Uses = Read;
  let Defs = [ST];
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;
}

def MulLow : OddArith<[Field1]>;
def DivSigned : OddArith<[]>;
def DivUnsigned : OddArith<[]>;
def : Pat<(mul GR32Odd:$lhs, GR32:$rhs), (MulLow $lhs, $rhs)>;
def : Pat<(sdiv GR32Odd:$lhs, GR32:$rhs), (DivSigned $lhs, $rhs)>;
def : Pat<(udiv GR32Odd:$lhs, GR32:$rhs), (DivUnsigned $lhs, $rhs)>;

def SLArr : ArithRR<0b0110000, "SLA">;
def SLLrr : ArithRR<0b0110001, "SLL">;
def SRArr : ArithRR<0b0110010, "SRA">;
def SRLrr : ArithRR<0b0110011, "SRL">;
def : Pat<(shl GR32:$src, GR32:$count), (SLLrr $src, $count)>;
// Register right shifts consume the negated count modulo 32.
def : Pat<(sra GR32:$src, GR32:$count), (SRArr $src, (NEG $count))>;
def : Pat<(srl GR32:$src, GR32:$count), (SRLrr $src, (NEG $count))>;

def RLrr : ArithRR<0b0110100, "RL">;

def LMOrr : SameFileRR<0b0110101, "LMO", (outs GR32:$dst), (ins GR32:$src)> {
  let hasSideEffects = 0; // The Z flag update is modeled by Defs = [ST].
}

def MODSrr : ArithRR<0b0110110, "MODS">;
def MODUrr : ArithRR<0b0110111, "MODU">;
def : Pat<(srem GR32:$lhs, GR32:$rhs), (MODSrr $lhs, $rhs)>;
def : Pat<(urem GR32:$lhs, GR32:$rhs), (MODUrr $lhs, $rhs)>;
def : Pat<(ctlz_zero_poison GR32:$src), (LMOrr $src)>;

let hasSideEffects = 0 in {
  def MOVXrr : ArithRR<0b1110110, "MOVX">;
  def MOVYrr : ArithRR<0b1110111, "MOVY">;
}

def ADDXYrr : ArithRR<0b1110000, "ADDXY">;
def SUBXYrr : ArithRR<0b1110001, "SUBXY">;

def CMPXYrr : SameFileRR<0b1110010, "CMPXY", (outs),
                        (ins GR32:$dst, GR32:$src)>;

def CPWrr : SameFileRR<0b1110011, "CPW", (outs GR32:$dst),
                       (ins GR32:$src)> {
  let Uses = [B5, B6];
}

def CVXYLrr : SameFileRR<0b1110100, "CVXYL", (outs GR32:$dst),
                         (ins GR32:$src)> {
  let Uses = [B3, B4];
  let hasSideEffects = 1; // Reads the pitch conversion and pixel size.
}

def CVSXYLrr : ArithRR<0b1110101, "CVSXYL"> {
  let Predicates = [HasTMS34020];
  let Uses = [B1];
  let hasSideEffects = 1; // Reads the pitch conversion and pixel size.
}

def RMOrr : SameFileRR<0b0111101, "RMO", (outs GR32:$dst), (ins GR32:$src)> {
  let Predicates = [HasTMS34020];
  let hasSideEffects = 0; // The Z flag update is modeled by Defs = [ST].
}

let Predicates = [HasTMS34020] in
def : Pat<(cttz_zero_poison GR32:$src), (RMOrr $src)>;

def JUMP : Instruction {
  bits<16> Inst;
  bits<5> src;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins GR32:$src);
  let AsmString = "JUMP\t$src";
  let isBranch = 1;
  let isIndirectBranch = 1;
  let isTerminator = 1;
  let isBarrier = 1;
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 0;

  let Inst{15-5} = 0x00b;
  let Inst{4-0} = src;
}

class SubroutineCall<int Bytes, dag Ins, string Assembly> : Instruction {
  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = (outs);
  let InOperandList = Ins;
  let AsmString = Assembly;
  let Uses = [SP];
  let Defs = [SP];
  let isCall = 1;
  let mayLoad = 0;
  let mayStore = 1;
  let hasSideEffects = 1;
}

class ABICall<int Bytes, dag Ins, string Assembly>
    : SubroutineCall<Bytes, Ins, Assembly> {
  let Uses = [SP, A14, Field1];
  let Defs = [SP, A14, A8, ST, Field0];
}

def CALL : ABICall<2, (ins GR32:$src), "CALL\t$src"> {
  bits<16> Inst;
  bits<5> src;
  let Inst{15-5} = 0x049;
  let Inst{4-0} = src;
  let Pattern = [(TMS340Call GR32:$src)];
}

class WideCall<int Bytes, dag Ins> : ABICall<Bytes, Ins, ""> {
  let isPseudo = 1;
  let isCodeGenOnly = 1;
  let Defs = [SP, A14, A8, A9, ST, Field0];
}

def CallWide : WideCall<2, (ins GR32:$src)> {
  let Pattern = [(TMS340CallWide GR32:$src)];
}

def RETS : Instruction {
  bits<16> Inst;
  bits<5> cleanup;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins i32imm:$cleanup);
  let AsmString = "RETS\t$cleanup";
  let Pattern = [(TMS340Ret timm:$cleanup)];
  let Uses = [SP];
  let Defs = [SP];
  let isReturn = 1;
  let isTerminator = 1;
  let isBarrier = 1;
  let mayLoad = 1;
  let mayStore = 0;
  let hasSideEffects = 0;
  let Inst{15-5} = 0x04b;
  let Inst{4-0} = cleanup;
}


def RegisterListMask : Operand<i32> {
  let PrintMethod = "printRegisterList";
}

class MultipleRegisters<bits<11> Opcode, string Mnemonic> : Instruction {
  bits<32> Inst;
  bits<5> ptr;
  bits<16> mask;
  let Namespace = "TMS340";
  let Size = 4;
  let OutOperandList = (outs GR32:$ptr);
  let InOperandList = (ins GR32:$oldPtr, RegisterListMask:$mask);
  let AsmString = Mnemonic#"\t$ptr$mask";
  let Constraints = "$oldPtr = $ptr";
  let hasSideEffects = 1;
  let Inst{15-5} = Opcode;
  let Inst{4-0} = ptr;
  let Inst{31-16} = mask;
}

def MMTM : MultipleRegisters<0x04c, "MMTM"> {
  let mayLoad = 0;
  let mayStore = 1;
}

def MMFM : MultipleRegisters<0x04d, "MMFM"> {
  let mayLoad = 1;
  let mayStore = 0;
}

class StatusStack<bits<16> Word, string Mnemonic> : Instruction {
  bits<16> Inst = Word;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins);
  let AsmString = Mnemonic;
  let Uses = [SP];
  let Defs = [SP];
  let hasSideEffects = 1;
}

def PUSHST : StatusStack<0x01e0, "PUSHST"> {
  let mayLoad = 0;
  let mayStore = 1;
}

def POPST : StatusStack<0x01c0, "POPST"> {
  let mayLoad = 1;
  let mayStore = 0;
}

def WordImm : Operand<i32> {
  let DecoderMethod = "decodeSignedImmediate<16>";
}

class SoftwareTrap<int Bytes, dag Ins, string Assembly> : Instruction {
  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = (outs);
  let InOperandList = Ins;
  let AsmString = Assembly;
  let isTrap = 1;
  let mayLoad = 1; // Reads the vector.
  let hasSideEffects = 1;
}

def TRAP : SoftwareTrap<2, (ins i32imm:$level), "TRAP\t$level"> {
  bits<16> Inst;
  bits<5> level;
  let Uses = [SP];
  let Defs = [SP];
  let mayStore = 1;
  let Inst{15-5} = 0x048;
  let Inst{4-0} = level;
}

def TRAP0 : SoftwareTrap<2, (ins), "TRAP\t0"> {
  bits<16> Inst = 0x0900;
  let isTerminator = 1;
  let isBarrier = 1;
  let mayStore = 0;
}

def TRAPL : SoftwareTrap<4, (ins WordImm:$level), "TRAPL\t$level"> {
  bits<32> Inst;
  bits<16> level;
  let Uses = [SP];
  let Defs = [SP];
  let mayStore = 1;
  let Predicates = [HasTMS34020];
  let Inst{31-16} = level;
  let Inst{15-0} = 0x080f;
}

class FixedSystemInst<bits<16> Word, string Mnemonic> : Instruction {
  bits<16> Inst = Word;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins);
  let AsmString = Mnemonic;
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;
}

def CLRC : FixedSystemInst<0x0320, "CLRC">;
def DINT : FixedSystemInst<0x0360, "DINT">;
def EINT : FixedSystemInst<0x0d60, "EINT">;
def SETC : FixedSystemInst<0x0de0, "SETC">;

def EMU10 : FixedSystemInst<0x0100, "EMU"> {
  let Predicates = [NoTMS34020];
}

def EMU20 : Instruction {
  bits<16> Inst;
  bits<5> count;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins i32imm:$count);
  let AsmString = "EMU\t$count";
  let Predicates = [HasTMS34020];
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;
  let Inst{15-5} = 0x008;
  let Inst{4-0} = count;
}

def IDLE : FixedSystemInst<0x0040, "IDLE"> {
  let Predicates = [HasTMS34020];
}

def CLIP : FixedSystemInst<0x08f2, "CLIP"> {
  let Predicates = [HasTMS34020];
  let Uses = [B2, B5, B6, B7];
  let Defs = [B2, B7];
}

let Predicates = [HasTMS34020] in {
  def SETCDP : FixedSystemInst<0x0273, "SETCDP"> {
    let Uses = [B3];
  }

  def SETCSP : FixedSystemInst<0x0251, "SETCSP"> {
    let Uses = [B1];
  }

  def SETCMP : FixedSystemInst<0x02fb, "SETCMP"> {
    let Uses = [B11];
  }
}

class PixelSearch<bits<16> Word, string Mnemonic>
    : FixedSystemInst<Word, Mnemonic> {
  let Predicates = [HasTMS34020];
  let Uses = [B8, B10, B11];
  let Defs = [B10, B11];
  let mayLoad = 1;
}

def FPIXEQ : PixelSearch<0x0abb, "FPIXEQ">;
def FPIXNE : PixelSearch<0x0adb, "FPIXNE">;

class PixelBlockWrite<bits<16> Word, string Assembly, list<Register> Inputs,
                      list<Register> Changed>
    : FixedSystemInst<Word, Assembly> {
  let Uses = Inputs;
  let Defs = Changed;
  let mayLoad = 1;
  let mayStore = 1;
}

class PixelBlockPseudo<int Bytes, dag Operands, list<dag> Patterns>
    : Instruction {
  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = (outs);
  let InOperandList = Operands;
  let Pattern = Patterns;
  let isPseudo = 1;
  let isCodeGenOnly = 1;
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 1;
  let Uses = [SP];
  let Defs = [ST];
}

def FillRect : PixelBlockPseudo<18,
    (ins GR32:$dst, GR32:$pitch, GR32:$extent, GR32:$color),
    [(int_tms340_pixel_fill GR32:$dst, GR32:$pitch, GR32:$extent,
                            GR32:$color)]>;

def BlitRect : PixelBlockPseudo<20,
    (ins GR32:$src, GR32:$src_pitch, GR32:$dst, GR32:$dst_pitch,
         GR32:$extent),
    [(int_tms340_pixel_blit GR32:$src, GR32:$src_pitch, GR32:$dst,
                            GR32:$dst_pitch, GR32:$extent)]>;

def DrawLine : PixelBlockPseudo<36,
    (ins GR32:$decision, GR32:$start, GR32:$pitch, GR32:$origin,
         GR32:$win_start, GR32:$win_end, GR32:$extent, GR32:$color0,
         GR32:$color1, GR32:$count, GR32:$diagonal, GR32:$straight,
         GR32:$pattern),
    [(int_tms340_pixel_line GR32:$decision, GR32:$start, GR32:$pitch,
                            GR32:$origin, GR32:$win_start, GR32:$win_end,
                            GR32:$extent, GR32:$color0, GR32:$color1,
                            GR32:$count, GR32:$diagonal, GR32:$straight,
                            GR32:$pattern)]>;

// Common records include the scratch registers changed on TMS34010.
def FILLL : PixelBlockWrite<0x0fc0, "FILL\tL", [B2, B3, B7, B9],
                            [B2, B10, B11, B12, B13, B14]>;
def FILLXY : PixelBlockWrite<0x0fe0, "FILL\tXY",
                             [B2, B3, B4, B5, B6, B7, B9],
                             [B2, B7, B10, B11, B12, B13, B14]>;

def PIXBLTLL : PixelBlockWrite<0x0f00, "PIXBLT\tL, L",
                               [B0, B1, B2, B3, B7],
                               [B0, B1, B2, B10, B11, B12, B13, B14]>;
def PIXBLTLXY : PixelBlockWrite<0x0f20, "PIXBLT\tL, XY",
                                [B0, B1, B2, B3, B4, B5, B6, B7],
                                [B0, B2, B7, B10, B11, B12, B13, B14]>;

def PIXBLTXYL : PixelBlockWrite<0x0f40, "PIXBLT\tXY, L",
                                [B0, B1, B2, B3, B4, B7],
                                [B0, B2, B10, B11, B12, B13, B14]>;
def PIXBLTXYXY : PixelBlockWrite<0x0f60, "PIXBLT\tXY, XY",
                                 [B0, B1, B2, B3, B4, B5, B6, B7],
                                 [B0, B2, B7, B10, B11, B12, B13, B14]>;

def PIXBLTBL : PixelBlockWrite<0x0f80, "PIXBLT\tB, L",
                               [B0, B1, B2, B3, B7, B8, B9],
                               [B0, B2, B10, B11, B12, B13, B14]>;
def PIXBLTBXY : PixelBlockWrite<0x0fa0, "PIXBLT\tB, XY",
                                [B0, B1, B2, B3, B4, B5, B6, B7, B8, B9],
                                [B0, B2, B7, B10, B11, B12, B13, B14]>;

class LineDraw<bits<8> High, string Mnemonic, list<Register> Inputs,
               list<Register> Changed> : Instruction {
  bits<16> Inst;
  bit algorithm;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins i32imm:$algorithm);
  let AsmString = Mnemonic#"\t$algorithm";
  let Uses = Inputs;
  let Defs = Changed;
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 1;
  let Inst{15-8} = High;
  let Inst{7} = algorithm;
  let Inst{6-0} = 0x1a;
}

def LINE : LineDraw<0xdf, "LINE",
                    [B0, B2, B3, B4, B5, B6, B7, B8, B9, B10, B11, B12, B13],
                    [B0, B2, B10, B13, B14]>;

def FLINE : LineDraw<0xde, "FLINE",
                     [B0, B2, B3, B7, B8, B9, B10, B11, B12, B13],
                     [B0, B2, B10]> {
  let Predicates = [HasTMS34020];
}

def LINIT : FixedSystemInst<0x0c57, "LINIT"> {
  let Predicates = [HasTMS34020];
  let Uses = [B2, B5, B6, B7];
  let Defs = [B0, B7, B10, B11, B12];
}

let Predicates = [HasTMS34020] in {
  def PFILLXY : PixelBlockWrite<0x0a37, "PFILL\tXY",
                                [B2, B3, B4, B5, B6, B7, B8, B9, B13, B14],
                                [B2, B7]>;
  def TFILLXY : PixelBlockWrite<0x0efa, "TFILL\tXY",
                                [B0, B1, B3, B4, B5, B6, B7, B9, B10, B11],
                                [B0, B2, B7, B11]>;
}

def PIXBLTLML : PixelBlockWrite<0x0e17, "PIXBLT\tL, M, L",
                                 [B0, B1, B2, B3, B7, B10, B11],
                                 [B0, B2, B10, B12, B14]> {
  let Predicates = [HasTMS34020];
}

def BLMOVE : Instruction {
  bits<16> Inst;
  bit src;
  bit dst;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins i32imm:$dst, i32imm:$src);
  let AsmString = "BLMOVE\t$src, $dst";
  let Predicates = [HasTMS34020];
  let Uses = [B0, B2, B7];
  let Defs = [B0, B2, B7];
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 1;
  let Inst{15-2} = 0x003c;
  let Inst{1} = src;
  let Inst{0} = dst;
}

// Keep the address inputs in file A until the printer emits the cross-file
// register moves. The memory instructions can only address one file.
def CopyBlock128 : Instruction {
  let Namespace = "TMS340";
  let isPseudo = 1;
  let isCodeGenOnly = 1;
  let Size = 10;
  let OutOperandList = (outs);
  let InOperandList = (ins GR32:$src, GR32:$dst);
  let Predicates = [HasTMS34020];
  let Defs = [B0, B2, B7, ST];
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

let Predicates = [HasTMS34020] in {
  def VBLTBL : PixelBlockWrite<0x0857, "VBLT\tB, L", [B0, B1, B2, B3, B7],
                                [B0, B2, B14]>;
  def VFILLL : PixelBlockWrite<0x0a57, "VFILL\tL", [B2, B3, B7], [B2]> {
    let mayLoad = 0;
  }
  def VLCOL : FixedSystemInst<0x0a00, "VLCOL"> {
    let Uses = [B9];
    let mayStore = 1;
  }
}

def MWAIT : FixedSystemInst<0x0080, "MWAIT"> {
  let Predicates = [HasTMS34020];
}

class CoprocessorInst<int Bytes, string Assembly, dag Outs, dag Ins>
    : Instruction {
  let Namespace = "TMS340";
  let Size = Bytes;
  let AsmString = Assembly;
  let OutOperandList = Outs;
  let InOperandList = Ins;
  let Predicates = [HasTMS34020];
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;
}

class CoprocessorCommandInst<string Assembly, dag Outs, dag Ins>
    : CoprocessorInst<6, Assembly, Outs, Ins> {
  bits<48> Inst;
  bits<21> command;
  bits<3> id;
  let Inst{31-24} = command{7-0};
  let Inst{44-32} = command{20-8};
  let Inst{47-45} = id;
}

def CEXECS : CoprocessorInst<4, "CEXEC\t$size, $command, $id", (outs),
                             (ins i32imm:$id, i32imm:$size, i32imm:$command)> {
  bits<32> Inst;
  bits<21> command;
  bits<3> id;
  bit size;
  let Inst{15-7} = 0x1b0;
  let Inst{6-1} = command{5-0};
  let Inst{0} = size;
  let Inst{28-16} = command{20-8};
  let Inst{31-29} = id;
}

def CEXECL : CoprocessorCommandInst<"CEXEC\t$size, $command, $id, L", (outs),
                                    (ins i32imm:$id, i32imm:$size, i32imm:$command)> {
  bit size;
  let Inst{15-0} = 0x0600;
  let Inst{22-16} = 0;
  let Inst{23} = size;
}

def CMOVCS : CoprocessorCommandInst<"CMOVCS\t$command, $id", (outs),
                                     (ins i32imm:$id, i32imm:$command)> {
  let Inst{15-0} = 0x0660;
  let Inst{23-16} = 0x01;
}

def CMOVGC1 : CoprocessorCommandInst<"CMOVGC\t$src, $command, $id", (outs),
                                      (ins i32imm:$id, GR32:$src, i32imm:$command)> {
  bits<5> src;
  let Inst{15-5} = 0x031;
  let Inst{4-0} = src;
  let Inst{23-16} = 0;
}

def CMOVGC2 : CoprocessorCommandInst<
    "CMOVGC\t$src1, $src2, $size, $command, $id", (outs),
    (ins i32imm:$id, GR32:$src1, GR32:$src2, i32imm:$size, i32imm:$command)> {
  bits<5> src1;
  bits<5> src2;
  bit size;
  let Inst{15-5} = 0x032;
  let Inst{4-0} = src1;
  let Inst{23} = size;
  let Inst{22-21} = 0;
  let Inst{20-16} = src2;
}

def CMOVCG1 : CoprocessorCommandInst<"CMOVCG\t$dst, $command, $id",
                                      (outs GR32:$dst),
                                      (ins i32imm:$command, i32imm:$id)> {
  bits<5> dst;
  let Inst{15-5} = 0x033;
  let Inst{4-0} = dst;
  let Inst{23-16} = 0;
}

def CMOVCG2 : CoprocessorCommandInst<"CMOVCG\t$dst1, $dst2, 1, $command, $id",
                                      (outs GR32:$dst1, GR32:$dst2),
                                      (ins i32imm:$command, i32imm:$id)> {
  bits<5> dst1;
  bits<5> dst2;
  let Inst{15-5} = 0x033;
  let Inst{4-0} = dst1;
  let Inst{23-21} = 0b100;
  let Inst{20-16} = dst2;
}

def CoprocessorCount64 : Operand<i32> {
  let DecoderMethod = "decodeCompactImmediate<16>";
}

class CoprocessorMemoryCountInst<string Assembly, bit Wide>
    : CoprocessorCommandInst<
          Assembly, (outs GR32:$ptr),
          (ins GR32:$oldPtr, !if(Wide, CoprocessorCount64, CompactImm):$count,
               i32imm:$command, i32imm:$id)> {
  bits<5> ptr;
  bits<5> count;
  bits<5> transfers = !if(Wide, {count{3-0}, 0}, count);
  let Constraints = "$oldPtr = $ptr";
  let Inst{23} = Wide;
  let Inst{22-21} = 0;
}

class CoprocessorToMemory<bits<11> Opcode, string Pointer, bit Wide>
    : CoprocessorMemoryCountInst<
          "CMOVCM\t"#Pointer#", $count, "#!if(Wide, "1", "0")#", $command, $id",
          Wide> {
  let Inst{15-5} = Opcode;
  let Inst{4-0} = ptr;
  let Inst{20-16} = transfers;
  let mayStore = 1;
}

def CMOVCMPost32 : CoprocessorToMemory<0x035, "*$ptr+", 0>;
def CMOVCMPost64 : CoprocessorToMemory<0x035, "*$ptr+", 1>;
def CMOVCMPre32 : CoprocessorToMemory<0x036, "-*$ptr", 0>;
def CMOVCMPre64 : CoprocessorToMemory<0x036, "-*$ptr", 1>;

class MemoryToCoprocessor<bits<11> Opcode, string Pointer, bit Wide>
    : CoprocessorMemoryCountInst<
          "CMOVMC\t"#Pointer#", $count, "#!if(Wide, "1", "0")#", $command, $id",
          Wide> {
  let Inst{15-5} = Opcode;
  let Inst{4-0} = transfers;
  let Inst{20-16} = ptr;
  let mayLoad = 1;
}

def CMOVMCPost32 : MemoryToCoprocessor<0x034, "*$ptr+", 0>;
def CMOVMCPost64 : MemoryToCoprocessor<0x034, "*$ptr+", 1>;
def CMOVMCPre32 : MemoryToCoprocessor<0x041, "-*$ptr", 0>;
def CMOVMCPre64 : MemoryToCoprocessor<0x041, "-*$ptr", 1>;

def CMOVMCReg : CoprocessorCommandInst<
    "CMOVMC\t*$ptr+, $count, $size, $command, $id", (outs GR32:$ptr),
    (ins GR32:$oldPtr, GR32:$count, i32imm:$size, i32imm:$command, i32imm:$id)> {
  bits<5> ptr;
  bits<5> count;
  bit size;
  let Constraints = "$oldPtr = $ptr";
  let Inst{15-5} = 0x037;
  let Inst{4-0} = count;
  let Inst{23} = size;
  let Inst{22-21} = 0;
  let Inst{20-16} = ptr;
  let mayLoad = 1;
}

class InterruptReturn<bits<16> Word, string Mnemonic>
    : FixedSystemInst<Word, Mnemonic> {
  let Uses = [SP];
  let Defs = [SP];
  let mayLoad = 1;
  let isReturn = 1;
  let isTerminator = 1;
  let isBarrier = 1;
}

def RETI : InterruptReturn<0x0940, "RETI"> {
  let Defs = [SP, ST, Field0, Field1];
  let Pattern = [(TMS340RetI)];
}

def RETM : InterruptReturn<0x0860, "RETM"> {
  let Predicates = [HasTMS34020];
}

class SystemRegisterInst<bits<11> Opcode, string Mnemonic, dag Outs, dag Ins>
    : Instruction {
  bits<16> Inst;
  bits<5> reg;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = Outs;
  let InOperandList = Ins;
  let AsmString = Mnemonic#"\t$reg";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;
  let Inst{15-5} = Opcode;
  let Inst{4-0} = reg;
}

def GETST : SystemRegisterInst<0x00c, "GETST", (outs GR32:$reg), (ins)>;
def PUTST : SystemRegisterInst<0x00d, "PUTST", (outs), (ins GR32:$reg)>;

def GETPC : SystemRegisterInst<0x00a, "GETPC", (outs GR32:$reg), (ins)>;

def EXGPC : SystemRegisterInst<0x009, "EXGPC", (outs GR32:$reg),
                               (ins GR32:$oldReg)> {
  let Constraints = "$oldReg = $reg";
  let isBranch = 1;
  let isIndirectBranch = 1;
  let isTerminator = 1;
  let isBarrier = 1;
}

def REV : SystemRegisterInst<0x001, "REV", (outs GR32:$reg), (ins)> {
  let hasSideEffects = 0;
}

def CVDXYL : SystemRegisterInst<0x054, "CVDXYL", (outs GR32:$reg),
                                (ins GR32:$oldReg)> {
  let Predicates = [HasTMS34020];
  let Constraints = "$oldReg = $reg";
  // The offset comes from register 4 in the file selected by Rd.
  let Uses = [A4, B3, B4];
}

def CVMXYL : SystemRegisterInst<0x053, "CVMXYL", (outs GR32:$reg),
                                (ins GR32:$oldReg)> {
  let Predicates = [HasTMS34020];
  let Constraints = "$oldReg = $reg";
  let Uses = [B11];
}

let Predicates = [HasTMS34020] in {
  def GETPS : SystemRegisterInst<0x016, "GETPS", (outs GR32:$reg), (ins)>;

  let Constraints = "$oldReg = $reg" in {
    def EXGPS : SystemRegisterInst<0x015, "EXGPS", (outs GR32:$reg),
                                   (ins GR32:$oldReg)>;
    def RPIX : SystemRegisterInst<0x014, "RPIX", (outs GR32:$reg),
                                  (ins GR32:$oldReg)>;
  }
}

def SETF : Instruction {
  bits<16> Inst;
  bits<5> fieldSize;
  bit extension;
  bit selector;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins CompactImm:$fieldSize, i32imm:$extension,
                           i32imm:$selector);
  let AsmString = "SETF\t$fieldSize, $extension, $selector";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;

  let Inst{15-10} = 0b000001;
  let Inst{9} = selector;
  let Inst{8-6} = 0b101;
  let Inst{5} = extension;
  let Inst{4-0} = fieldSize;
}

class FieldRegInst<bits<6> Opcode, bits<4> SubOpcode, string Mnemonic>
    : Instruction {
  bits<16> Inst;
  bits<5> dst;
  bit selector;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs GR32:$dst);
  let InOperandList = (ins GR32:$oldDst, i32imm:$selector);
  let AsmString = Mnemonic#"\t$dst, $selector";
  let Constraints = "$oldDst = $dst";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1;

  let Inst{15-10} = Opcode;
  let Inst{9} = selector;
  let Inst{8-5} = SubOpcode;
  let Inst{4-0} = dst;
}

def EXGF : FieldRegInst<0b110101, 0b1000, "EXGF">;
def SEXT : FieldRegInst<0b000001, 0b1000, "SEXT">;
def ZEXT : FieldRegInst<0b000001, 0b1001, "ZEXT">;

class IndirectFieldMove<bits<6> Opcode, dag Outs, dag Ins>
    : SameFileRRBase<{Opcode, 0}, "MOVE", Outs, Ins, 2> {
  bits<16> Inst = RegWord;
  bit selector;
  let Inst{9} = selector;
  let DecoderMethod = "decodeSameFileWithField";
}

def MOVErm : IndirectFieldMove<0b100000, (outs),
                              (ins GR32:$dst, GR32:$src, i32imm:$selector)> {
  let AsmString = "MOVE\t$src, *$dst, $selector";
  let mayStore = 1;
  let hasSideEffects = 0;
  let Uses = [Field1];
}

def MOVEmr : IndirectFieldMove<0b100001, (outs GR32:$dst),
                              (ins GR32:$src, i32imm:$selector)> {
  let AsmString = "MOVE\t*$src, $dst, $selector";
  let mayLoad = 1;
  let Uses = [Field1];
  let Defs = [ST];
}

def MOVEmm : IndirectFieldMove<0b100010, (outs),
                              (ins GR32:$dst, GR32:$src, i32imm:$selector)> {
  let AsmString = "MOVE\t*$src, *$dst, $selector";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

class FieldMoveUpdateDst<bits<6> Opcode, string Operands>
    : IndirectFieldMove<Opcode, (outs GR32:$dst),
                        (ins GR32:$src, GR32:$oldDst, i32imm:$selector)> {
  let AsmString = "MOVE\t"#Operands#", $selector";
  let Constraints = "$oldDst = $dst";
  let DecoderMethod = "decodeSameFileWithField<true, false>";
  let Uses = [Field1];
  let mayStore = 1;
  let hasSideEffects = 0;
}

class FieldMoveUpdateSrc<bits<6> Opcode, string Operands>
    : IndirectFieldMove<Opcode, (outs GR32:$dst, GR32:$src),
                        (ins GR32:$oldSrc, i32imm:$selector)> {
  let AsmString = "MOVE\t"#Operands#", $selector";
  let Constraints = "$oldSrc = $src";
  let DecoderMethod = "decodeSameFileWithField<false, true>";
  let Uses = [Field1];
  let mayLoad = 1;
  let Defs = [ST];
}

class FieldMoveUpdateBoth<bits<6> Opcode, string Operands>
    : IndirectFieldMove<Opcode, (outs GR32:$dst, GR32:$src),
                        (ins GR32:$oldDst, GR32:$oldSrc, i32imm:$selector)> {
  let AsmString = "MOVE\t"#Operands#", $selector";
  let Constraints = "$oldDst = $dst, $oldSrc = $src";
  let DecoderMethod = "decodeSameFileWithField<true, true>";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVErmp : FieldMoveUpdateDst<0b100100, "$src, *$dst+">;
def MOVEmpr : FieldMoveUpdateSrc<0b100101, "*$src+, $dst">;
def MOVEmpmp : FieldMoveUpdateBoth<0b100110, "*$src+, *$dst+">;

def MOVErmd : FieldMoveUpdateDst<0b101000, "$src, -*$dst">;
def MOVEmdr : FieldMoveUpdateSrc<0b101001, "-*$src, $dst">;
def MOVEmdmd : FieldMoveUpdateBoth<0b101010, "-*$src, -*$dst">;

def MOVBrm : SameFileRR<0b1000110, "MOVB", (outs), (ins GR32:$dst, GR32:$src)> {
  let AsmString = "MOVB\t$src, *$dst";
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVBmr : SameFileRR<0b1000111, "MOVB", (outs GR32:$dst), (ins GR32:$src)> {
  let AsmString = "MOVB\t*$src, $dst";
  let mayLoad = 1;
}

def MOVBmm : SameFileRR<0b1001110, "MOVB", (outs), (ins GR32:$dst, GR32:$src)> {
  let AsmString = "MOVB\t*$src, *$dst";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

def PIXTrm : SameFileRR<0b1111100, "PIXT", (outs), (ins GR32:$dst, GR32:$src)> {
  let AsmString = "PIXT\t$src, *$dst";
  let mayLoad = 1; // Pixel processing may read the old destination pixel.
  let mayStore = 1;
  let Defs = [];
  let Pattern = [(int_tms340_pixel_store GR32:$dst, GR32:$src)];
}

def PIXTmr : SameFileRR<0b1111101, "PIXT", (outs GR32:$dst), (ins GR32:$src)> {
  let AsmString = "PIXT\t*$src, $dst";
  let mayLoad = 1;
}

def PIXTmm : SameFileRR<0b1111110, "PIXT", (outs), (ins GR32:$dst, GR32:$src)> {
  let AsmString = "PIXT\t*$src, *$dst";
  let mayLoad = 1;
  let mayStore = 1;
  let Pattern = [(int_tms340_pixel_copy GR32:$dst, GR32:$src)];
}

def PIXTrxy : SameFileRR<0b1111000, "PIXT", (outs),
                         (ins GR32:$dst, GR32:$src)> {
  let AsmString = "PIXT\t$src, *${dst}.XY";
  let Uses = [B3, B4, B5, B6];
  let mayLoad = 1; // Pixel processing may read the old destination pixel.
  let mayStore = 1;
}

def PIXTxyr : SameFileRR<0b1111001, "PIXT", (outs GR32:$dst),
                         (ins GR32:$src)> {
  let AsmString = "PIXT\t*${src}.XY, $dst";
  let Uses = [B1, B4];
  let mayLoad = 1;
}

def PIXTxyxy : SameFileRR<0b1111010, "PIXT", (outs),
                          (ins GR32:$dst, GR32:$src)> {
  let AsmString = "PIXT\t*${src}.XY, *${dst}.XY";
  let Uses = [B1, B3, B4, B5, B6];
  let mayLoad = 1;
  let mayStore = 1;
}

def DRAVrr : ArithRR<0b1111011, "DRAV"> {
  let Uses = [B3, B4, B5, B6, B9];
  let mayLoad = 1; // Pixel processing may read the old destination pixel.
  let mayStore = 1;
}

def SWAPF : ArithRR<0b0111111, "SWAPF"> {
  let AsmString = "SWAPF\t*$src, $dst, 0";
  let Predicates = [HasTMS34020];
  let mayLoad = 1;
  let mayStore = 1;
}

class SameFileRROffset<bits<7> Opcode, string Mnemonic, dag Outs, dag Ins>
    : SameFileRRBase<Opcode, Mnemonic, Outs, Ins, 4> {
  bits<32> Inst;
  bits<16> offset;
  let Inst{15-0} = RegWord;
  let Inst{31-16} = offset;
  let DecoderMethod = "decodeSameFileWithOffset";
}

class FieldMoveOffset<bits<6> Opcode, dag Outs, dag Ins>
    : SameFileRROffset<{Opcode, 0}, "MOVE", Outs, Ins> {
  bit selector;
  let Inst{9} = selector;
  let DecoderMethod = "decodeSameFileWithFieldOffset";
}

def MOVErmo : FieldMoveOffset<0b101100, (outs),
    (ins GR32:$dst, GR32:$src, WordImm:$offset, i32imm:$selector)> {
  let AsmString = "MOVE\t$src, *$dst($offset), $selector";
  let Uses = [Field1];
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVEmor : FieldMoveOffset<0b101101, (outs GR32:$dst),
    (ins GR32:$src, WordImm:$offset, i32imm:$selector)> {
  let AsmString = "MOVE\t*$src($offset), $dst, $selector";
  let Uses = [Field1];
  let mayLoad = 1;
  let Defs = [ST];
}

def FrameSlot : ComplexPattern<i32, 1, "selectFrameSlot", [frameindex]>;
def : Pat<(i32 (load FrameSlot:$base)), (MOVEmor $base, 0, 1)>;
def : Pat<(store i32:$src, FrameSlot:$base), (MOVErmo $base, $src, 0, 1)>;

def MOVEmomp : FieldMoveOffset<0b110100, (outs GR32:$dst),
    (ins GR32:$oldDst, GR32:$src, WordImm:$offset, i32imm:$selector)> {
  let AsmString = "MOVE\t*$src($offset), *$dst+, $selector";
  let Constraints = "$oldDst = $dst";
  let DecoderMethod = "decodeSameFileWithFieldOffset<true>";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVBrmo : SameFileRROffset<0b1010110, "MOVB", (outs),
                               (ins GR32:$dst, GR32:$src, WordImm:$offset)> {
  let AsmString = "MOVB\t$src, *$dst($offset)";
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVBmor : SameFileRROffset<0b1010111, "MOVB", (outs GR32:$dst),
                               (ins GR32:$src, WordImm:$offset)> {
  let AsmString = "MOVB\t*$src($offset), $dst";
  let mayLoad = 1;
}

class SameFileRRTwoOffsets<bits<7> Opcode, string Mnemonic, dag Ins>
    : SameFileRRBase<Opcode, Mnemonic, (outs), Ins, 6> {
  bits<48> Inst;
  bits<16> srcOffset;
  bits<16> dstOffset;
  let Inst{15-0} = RegWord;
  let Inst{31-16} = srcOffset;
  let Inst{47-32} = dstOffset;
  let AsmString = Mnemonic#"\t*$src($srcOffset), *$dst($dstOffset)";
  let DecoderMethod = "decodeSameFileWithTwoOffsets";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVBmomo : SameFileRRTwoOffsets<0b1011110, "MOVB",
    (ins GR32:$dst, GR32:$src, WordImm:$srcOffset, WordImm:$dstOffset)>;

def MOVEmomo : SameFileRRTwoOffsets<0b1011100, "MOVE",
    (ins GR32:$dst, GR32:$src, WordImm:$srcOffset, WordImm:$dstOffset,
         i32imm:$selector)> {
  bit selector;
  let Inst{9} = selector;
  let AsmString = "MOVE\t*$src($srcOffset), *$dst($dstOffset), $selector";
  let DecoderMethod = "decodeSameFileWithTwoFieldOffsets";
  let Uses = [Field1];
}

def LongImm : Operand<i32> {
  let EncoderMethod = "encodeBitAddress";
  let DecoderMethod = "decodeSignedImmediate<32>";
}

def ComplementedWordImm : Operand<i32> {
  let EncoderMethod = "encodeComplementedImmediate";
  let DecoderMethod = "decodeSignedImmediate<16, true>";
}

def ComplementedLongImm : Operand<i32> {
  let EncoderMethod = "encodeComplementedImmediate";
  let DecoderMethod = "decodeSignedImmediate<32, true>";
}

def LongImmReg : RegisterOperand<GR32> {
  let PrintMethod = "printLongImmRegister";
}

class ExtendedImmInst<int Bytes, string Mnemonic, dag Outs, dag Ins,
                      string Suffix> : Instruction {
  bits<5> dst;

  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = Outs;
  let InOperandList = Ins;
  let AsmString = Mnemonic#"\t$imm, $dst"#Suffix;
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1; // Updates status flags.
}

class WordImmInst<bits<11> Opcode, string Mnemonic, dag Outs, dag Ins>
    : ExtendedImmInst<4, Mnemonic, Outs, Ins, ", W"> {
  bits<32> Inst;
  bits<16> imm;

  let Inst{31-16} = imm;
  let Inst{15-5} = Opcode;
  let Inst{4-0} = dst;
}

class LongImmInst<bits<11> Opcode, string Mnemonic, dag Outs, dag Ins>
    : ExtendedImmInst<6, Mnemonic, Outs, Ins, ""> {
  bits<48> Inst;
  bits<32> imm;

  let Inst{47-16} = imm;
  let Inst{15-5} = Opcode;
  let Inst{4-0} = dst;
}

def BitAddress : Operand<i32> {
  let EncoderMethod = "encodeBitAddress";
}

def CALLA : ABICall<6, (ins BitAddress:$target), "CALLA\t$target"> {
  bits<48> Inst;
  bits<32> target;
  let Inst{15-0} = 0x0d5f;
  let Inst{47-16} = target;
  let Pattern = [(TMS340Call tglobaladdr:$target)];
}

def CallAbsWide : WideCall<6, (ins BitAddress:$target)> {
  let Pattern = [(TMS340CallWide tglobaladdr:$target)];
}

def : Pat<(TMS340Call texternalsym:$target), (CALLA texternalsym:$target)>;
def : Pat<(TMS340CallWide texternalsym:$target),
          (CallAbsWide texternalsym:$target)>;

class DirectJump<bits<4> Condition, int Bytes, Operand Target, string Assembly>
    : Instruction {
  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = (outs);
  let InOperandList = (ins Target:$target);
  let AsmString = Assembly;
  let isBranch = 1;
  let isTerminator = 1;
  let isBarrier = !eq(Condition, 0);
  let Uses = !if(!eq(Condition, 0), [], [ST]);
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 0;
}

class AbsoluteJump<bits<4> Condition, string Mnemonic>
    : DirectJump<Condition, 6, BitAddress, Mnemonic#"\t$target"> {
  bits<48> Inst;
  bits<32> target;

  let Inst{15-12} = 0b1100;
  let Inst{11-8} = Condition;
  let Inst{7-0} = 0x80;
  let Inst{47-16} = target;
}

def JAUC : AbsoluteJump<0, "JAUC">;
def JAP : AbsoluteJump<1, "JAP">;
def JALS : AbsoluteJump<2, "JALS">;
def JAHI : AbsoluteJump<3, "JAHI">;
def JALT : AbsoluteJump<4, "JALT">;
def JAGE : AbsoluteJump<5, "JAGE">;
def JALE : AbsoluteJump<6, "JALE">;
def JAGT : AbsoluteJump<7, "JAGT">;
def JALO : AbsoluteJump<8, "JALO">;
def JAHS : AbsoluteJump<9, "JAHS">;
def JAEQ : AbsoluteJump<10, "JAEQ">;
def JANE : AbsoluteJump<11, "JANE">;
def JAV : AbsoluteJump<12, "JAV">;
def JANV : AbsoluteJump<13, "JANV">;
def JAN : AbsoluteJump<14, "JAN">;
def JANN : AbsoluteJump<15, "JANN">;

class RelativeJumpTarget<string Decoder> : Operand<i32> {
  let PrintMethod = "printRelativeTarget";
  let DecoderMethod = Decoder;
}

def ShortJumpTarget : RelativeJumpTarget<"decodeSignedImmediate<8>"> {
  let EncoderMethod = "encodeRelativeTarget";
}
def LongJumpTarget : RelativeJumpTarget<"decodeSignedImmediate<16>"> {
  let EncoderMethod = "encodeRelativeTarget";
}

def CALLR : SubroutineCall<4, (ins LongJumpTarget:$target), "CALLR\t$target"> {
  bits<32> Inst;
  bits<16> target;
  let Inst{15-0} = 0x0d3f;
  let Inst{31-16} = target;
}

class ShortRelativeJump<bits<4> Condition, string Mnemonic>
    : DirectJump<Condition, 2, ShortJumpTarget, Mnemonic#"\t$target"> {
  bits<16> Inst;
  bits<8> target;
  let Inst{15-12} = 0b1100;
  let Inst{11-8} = Condition;
  let Inst{7-0} = target;
}

class LongRelativeJump<bits<4> Condition, string Mnemonic>
    : DirectJump<Condition, 4, LongJumpTarget, Mnemonic#"\t$target, L"> {
  bits<32> Inst;
  bits<16> target;
  let Inst{15-12} = 0b1100;
  let Inst{11-8} = Condition;
  let Inst{7-0} = 0;
  let Inst{31-16} = target;
}

def JRUC : ShortRelativeJump<0, "JRUC">;
def JRUCL : LongRelativeJump<0, "JRUC">;
def JRP : ShortRelativeJump<1, "JRP">;
def JRPL : LongRelativeJump<1, "JRP">;
def JRLS : ShortRelativeJump<2, "JRLS">;
def JRLSL : LongRelativeJump<2, "JRLS">;
def JRHI : ShortRelativeJump<3, "JRHI">;
def JRHIL : LongRelativeJump<3, "JRHI">;
def JRLT : ShortRelativeJump<4, "JRLT">;
def JRLTL : LongRelativeJump<4, "JRLT">;
def JRGE : ShortRelativeJump<5, "JRGE">;
def JRGEL : LongRelativeJump<5, "JRGE">;
def JRLE : ShortRelativeJump<6, "JRLE">;
def JRLEL : LongRelativeJump<6, "JRLE">;
def JRGT : ShortRelativeJump<7, "JRGT">;
def JRGTL : LongRelativeJump<7, "JRGT">;
def JRLO : ShortRelativeJump<8, "JRLO">;
def JRLOL : LongRelativeJump<8, "JRLO">;
def JRHS : ShortRelativeJump<9, "JRHS">;
def JRHSL : LongRelativeJump<9, "JRHS">;
def JREQ : ShortRelativeJump<10, "JREQ">;
def JREQL : LongRelativeJump<10, "JREQ">;
def JRNE : ShortRelativeJump<11, "JRNE">;
def JRNEL : LongRelativeJump<11, "JRNE">;
def JRV : ShortRelativeJump<12, "JRV">;
def JRVL : LongRelativeJump<12, "JRV">;
def JRNV : ShortRelativeJump<13, "JRNV">;
def JRNVL : LongRelativeJump<13, "JRNV">;
def JRN : ShortRelativeJump<14, "JRN">;
def JRNL : LongRelativeJump<14, "JRN">;
def JRNN : ShortRelativeJump<15, "JRNN">;
def JRNNL : LongRelativeJump<15, "JRNN">;

def ShortLoopTarget : RelativeJumpTarget<"decodeShortLoopTarget"> {
  let PrintMethod = "printShortLoopTarget";
  let EncoderMethod = "encodeShortLoopTarget";
}

class LoopJump<int Bytes, Operand Target, string Mnemonic> : Instruction {
  bits<5> dst;
  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = (outs GR32:$dst);
  let InOperandList = (ins GR32:$oldDst, Target:$target);
  let Constraints = "$oldDst = $dst";
  let AsmString = Mnemonic#"\t$dst, $target";
  let isBranch = 1;
  let isTerminator = 1;
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 0;
}

class LongLoopJump<bits<11> Opcode, string Mnemonic>
    : LoopJump<4, LongJumpTarget, Mnemonic> {
  bits<32> Inst;
  bits<16> target;
  let Inst{15-5} = Opcode;
  let Inst{4-0} = dst;
  let Inst{31-16} = target;
}

def DSJ : LongLoopJump<0x06c, "DSJ">;
def DSJEQ : LongLoopJump<0x06d, "DSJEQ">;
def DSJNE : LongLoopJump<0x06e, "DSJNE">;

def DSJS : LoopJump<2, ShortLoopTarget, "DSJS"> {
  bits<16> Inst;
  bits<6> target;
  let Inst{15-11} = 0b00111;
  let Inst{10-5} = target;
  let Inst{4-0} = dst;
}

def NOP : Instruction {
  bits<16> Inst = 0x0300;
  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs);
  let InOperandList = (ins);
  let AsmString = "NOP";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 0;
}

class FieldMoveAbsolute<bits<11> Opcode, dag Outs, dag Ins>
    : LongImmInst<Opcode, "MOVE", Outs, Ins> {
  bit selector;
  let Inst{9} = selector;
}

def MOVEra : FieldMoveAbsolute<0x02c, (outs),
    (ins BitAddress:$imm, GR32:$src, i32imm:$selector)> {
  bits<5> src;
  let Inst{4-0} = src;
  let AsmString = "MOVE\t$src, @$imm, $selector";
  let Uses = [Field1];
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVEar : FieldMoveAbsolute<0x02d, (outs GR32:$dst),
    (ins BitAddress:$imm, i32imm:$selector)> {
  let AsmString = "MOVE\t@$imm, $dst, $selector";
  let Uses = [Field1];
  let mayLoad = 1;
  let Defs = [ST];
}

// The TI C ABI keeps field 1 at 32 bits at ordinary call boundaries.
def AbsoluteGlobal : ComplexPattern<i32, 1, "selectAbsoluteGlobal", [globaladdr]>;
def : Pat<(i32 (load AbsoluteGlobal:$addr)), (MOVEar $addr, 1)>;
def : Pat<(store i32:$src, AbsoluteGlobal:$addr), (MOVEra $addr, $src, 1)>;

// IR addresses count bytes. Rotating recovers the native bit address,
// including any sub-byte position carried in the high three bits.
def : Pat<(i32 (load GR32:$addr)), (MOVEmr (RLri $addr, 3), 1)>;
def : Pat<(store i32:$src, GR32:$addr), (MOVErm (RLri $addr, 3), $src, 1)>;

def MOVEamp : FieldMoveAbsolute<0x6a0, (outs GR32:$dst),
    (ins GR32:$oldDst, BitAddress:$imm, i32imm:$selector)> {
  let AsmString = "MOVE\t@$imm, *$dst+, $selector";
  let Constraints = "$oldDst = $dst";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVBra : LongImmInst<0x02f, "MOVB", (outs),
                         (ins BitAddress:$imm, GR32:$src)> {
  bits<5> src;
  let Inst{4-0} = src;
  let AsmString = "MOVB\t$src, @$imm";
  let mayStore = 1;
  let hasSideEffects = 0;
}

def MOVBar : LongImmInst<0x03f, "MOVB", (outs GR32:$dst),
                         (ins BitAddress:$imm)> {
  let AsmString = "MOVB\t@$imm, $dst";
  let mayLoad = 1;
  let Defs = [ST];
}

// The printer expands each custom-width access to a field-0 SETF followed
// immediately by MOVE. It is a single scheduling unit that clobbers F0.
class NarrowAccess<dag Outs, dag Ins, int Bytes> : Instruction {
  let Namespace = "TMS340";
  let isPseudo = 1;
  let isCodeGenOnly = 1;
  let Size = Bytes;
  let OutOperandList = Outs;
  let InOperandList = Ins;
}

let mayLoad = 1, mayStore = 0, hasSideEffects = 0, Defs = [Field0, ST] in {
  def LoadNarrowGlobal : NarrowAccess<(outs GR32:$dst),
      (ins BitAddress:$addr, i32imm:$width, i32imm:$extend), 8>;
  def LoadNarrowFrame : NarrowAccess<(outs GR32:$dst),
      (ins GR32:$base, WordImm:$offset, i32imm:$width, i32imm:$extend), 6>;
  def LoadNarrowIndirect : NarrowAccess<(outs GR32:$dst),
      (ins GR32:$addr, i32imm:$width, i32imm:$extend), 4>;
}

let mayLoad = 0, mayStore = 1, hasSideEffects = 0, Defs = [Field0] in {
  def StoreNarrowGlobal : NarrowAccess<(outs),
      (ins BitAddress:$addr, GR32:$src, i32imm:$width, i32imm:$extend), 8>;
  def StoreNarrowFrame : NarrowAccess<(outs),
      (ins GR32:$base, GR32:$src, WordImm:$offset, i32imm:$width, i32imm:$extend), 6>;
  def StoreNarrowIndirect : NarrowAccess<(outs),
      (ins GR32:$addr, GR32:$src, i32imm:$width, i32imm:$extend), 4>;
}

multiclass LoadNarrowField<PatFrag Load, int Width, int Extend> {
  def : Pat<(i32 (Load AbsoluteGlobal:$addr)),
            (LoadNarrowGlobal $addr, Width, Extend)>;
  def : Pat<(i32 (Load FrameSlot:$base)),
            (LoadNarrowFrame $base, 0, Width, Extend)>;
  def : Pat<(i32 (Load GR32:$addr)),
            (LoadNarrowIndirect (RLri $addr, 3), Width, Extend)>;
}

multiclass LoadSignedByte<PatFrag Load> {
  def : Pat<(i32 (Load AbsoluteGlobal:$addr)), (MOVBar $addr)>;
  def : Pat<(i32 (Load FrameSlot:$base)), (MOVBmor $base, 0)>;
  def : Pat<(i32 (Load GR32:$addr)), (MOVBmr (RLri $addr, 3))>;
}

defm : LoadSignedByte<sextloadi8>;
defm : LoadSignedByte<extloadi8>;
defm : LoadNarrowField<zextloadi8, 8, 0>;
defm : LoadNarrowField<sextloadi16, 16, 1>;
defm : LoadNarrowField<zextloadi16, 16, 0>;
defm : LoadNarrowField<extloadi16, 16, 0>;

def : Pat<(truncstorei8 i32:$src, AbsoluteGlobal:$addr), (MOVBra $addr, $src)>;
def : Pat<(truncstorei8 i32:$src, FrameSlot:$base), (MOVBrmo $base, $src, 0)>;
def : Pat<(truncstorei16 i32:$src, AbsoluteGlobal:$addr),
          (StoreNarrowGlobal $addr, $src, 16, 0)>;
def : Pat<(truncstorei16 i32:$src, FrameSlot:$base),
          (StoreNarrowFrame $base, $src, 0, 16, 0)>;
def : Pat<(truncstorei8 i32:$src, GR32:$addr),
          (MOVBrm (RLri $addr, 3), $src)>;
def : Pat<(truncstorei16 i32:$src, GR32:$addr),
          (StoreNarrowIndirect (RLri $addr, 3), $src, 16, 0)>;

class AbsoluteMoveCopy<bits<16> Opcode, string Mnemonic, dag Ins>
    : Instruction {
  bits<80> Inst;
  bits<32> src;
  bits<32> dst;

  let Namespace = "TMS340";
  let Size = 10;
  let OutOperandList = (outs);
  let InOperandList = Ins;
  let AsmString = Mnemonic#"\t@$src, @$dst";
  let mayLoad = 1;
  let mayStore = 1;
  let hasSideEffects = 0;

  let Inst{15-0} = Opcode;
  let Inst{47-16} = src;
  let Inst{79-48} = dst;
}

def MOVBaa : AbsoluteMoveCopy<0x0340, "MOVB",
    (ins BitAddress:$dst, BitAddress:$src)>;

def MOVEaa : AbsoluteMoveCopy<0x05c0, "MOVE",
    (ins BitAddress:$dst, BitAddress:$src, i32imm:$selector)> {
  bit selector;
  let Inst{9} = selector;
  let AsmString = "MOVE\t@$src, @$dst, $selector";
}

multiclass TiedImm<bits<11> WordOpcode, bits<11> LongOpcode, string Mnemonic,
                   Operand WImm, Operand LImm> {
  let Constraints = "$oldDst = $dst" in {
    def W : WordImmInst<WordOpcode, Mnemonic, (outs GR32:$dst),
                        (ins GR32:$oldDst, WImm:$imm)>;
    def L : LongImmInst<LongOpcode, Mnemonic, (outs LongImmReg:$dst),
                        (ins GR32:$oldDst, LImm:$imm)>;
  }
}

class LogicImm<bits<11> Opcode, string Mnemonic, Operand Imm>
    : LongImmInst<Opcode, Mnemonic, (outs GR32:$dst),
                  (ins GR32:$oldDst, Imm:$imm)> {
  let Constraints = "$oldDst = $dst";
}

def ANDI : LogicImm<0x05c, "ANDI", ComplementedLongImm>;
def ORI : LogicImm<0x05d, "ORI", LongImm>;
def XORI : LogicImm<0x05e, "XORI", LongImm>;

def ADDXYI : LongImmInst<0x060, "ADDXYI", (outs GR32:$dst),
                         (ins GR32:$oldDst, LongImm:$imm)> {
  let Predicates = [HasTMS34020];
  let Constraints = "$oldDst = $dst";
}

let Defs = [ST] in {
def MOVIW : WordImmInst<0x04e, "MOVI", (outs GR32:$dst), (ins WordImm:$imm)>;
def MOVIL : LongImmInst<0x04f, "MOVI", (outs LongImmReg:$dst),
                        (ins LongImm:$imm)>;

defm ADDI : TiedImm<0x058, 0x059, "ADDI", WordImm, LongImm>;
defm SUBI : TiedImm<0x05f, 0x068, "SUBI", ComplementedWordImm,
                    ComplementedLongImm>;
def CMPIW : WordImmInst<0x05a, "CMPI", (outs),
                        (ins GR32:$dst, ComplementedWordImm:$imm)>;
def CMPIL : LongImmInst<0x05b, "CMPI", (outs),
                        (ins LongImmReg:$dst, ComplementedLongImm:$imm)>;
} // Defs = [ST]

def NativeFrameAddress : Instruction {
  let Namespace = "TMS340";
  let isPseudo = 1;
  let isCodeGenOnly = 1;
  let Size = 8;
  let OutOperandList = (outs GR32:$dst);
  let InOperandList = (ins GR32:$frame);
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 0;
  let Defs = [ST];
}

// Keep the compare and branch together until emission: PHI elimination
// may insert a flag-setting register copy before the branch.
multiclass CompareBranch<dag CompareOps, int CompareSize> {
  let Namespace = "TMS340", isPseudo = 1, isCodeGenOnly = 1,
      mayLoad = 0, mayStore = 0, hasSideEffects = 0 in {
    def Branch : Instruction {
      let Size = !add(CompareSize, 2);
      let isBranch = 1;
      let isTerminator = 1;
      let OutOperandList = (outs);
      let InOperandList = !con((ins ShortJumpTarget:$target,
                                  i32imm:$condition), CompareOps);
      let Defs = [ST];
    }
    def Select : Instruction {
      let usesCustomInserter = 1;
      let OutOperandList = (outs GR32:$dst);
      let InOperandList = !con((ins GR32:$ifTrue, GR32:$ifFalse,
                                  i32imm:$condition), CompareOps);
    }
  }
}

defm CmpReg : CompareBranch<(ins GR32:$lhs, GR32:$rhs), 2>;
defm CmpWord : CompareBranch<(ins GR32:$lhs, i32imm:$rhs), 4>;
defm CmpLong : CompareBranch<(ins GR32:$lhs, i32imm:$rhs), 6>;

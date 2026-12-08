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

def FeatureTMS34020
    : SubtargetFeature<"tms34020", "HasTMS34020", "true",
                       "Enable TMS34020 instructions">;
def HasTMS34020 : Predicate<"Subtarget->hasTMS34020()">,
                  AssemblerPredicate<(all_of FeatureTMS34020), "TMS34020">;

def : Processor<"tms34010", NoItineraries, []>;
def : Processor<"tms34020", NoItineraries, [FeatureTMS34020]>;

class TMS340Reg<string Name, bits<5> Encoding> : Register<Name> {
  let Namespace = "TMS340";
  let HWEncoding{4-0} = Encoding;
}

foreach I = 0-14 in {
  def A#I : TMS340Reg<"A"#I, I>;
  def B#I : TMS340Reg<"B"#I, !add(I, 16)>;
}

def B15 : TMS340Reg<"B15", 31>;

// Both encodings refer to the stack pointer. Keep them distinct in MC
// instructions so disassembling and reassembling preserves the bank bit.
def SP : TMS340Reg<"SP", 15> {
  let Aliases = [B15];
}
// Keep the register class in encoding order for the MC decoder.
def GR32 : RegisterClass<"TMS340", [i32], 32,
                        (add (sequence "A%u", 0, 14), SP,
                             (sequence "B%u", 0, 15))>;

defm : RemapAllTargetPseudoPointerOperands<GR32>;

def CompactImm : Operand<i32> {
  let DecoderMethod = "decodeCompactImmediate";
}

class CompactImmInst<bits<6> Opcode, string Mnemonic, dag Inputs>
    : Instruction {
  bits<16> Inst;
  bits<5> dst;
  bits<5> imm;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = (outs GR32:$dst);
  let InOperandList = Inputs;
  let AsmString = Mnemonic#"\t$imm, $dst";
  let mayLoad = 0;
  let mayStore = 0;

  let Inst{15-10} = Opcode;
  let Inst{9-5} = imm;
  let Inst{4-0} = dst;
}

def MOVK : CompactImmInst<0b000110, "MOVK", (ins CompactImm:$imm)> {
  let hasSideEffects = 0;
}

class CompactArithInst<bits<6> Opcode, string Mnemonic>
    : CompactImmInst<Opcode, Mnemonic, (ins GR32:$oldDst, CompactImm:$imm)> {
  let Constraints = "$oldDst = $dst";
  let hasSideEffects = 1; // Updates status flags.
}

def ADDK : CompactArithInst<0b000100, "ADDK">;
def SUBK : CompactArithInst<0b000101, "SUBK">;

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

  let Inst{15-10} = 0b010011;
  let Inst{9} = dst{4}; // M: source and destination are in different files.
  let Inst{8-5} = src{3-0};
  let Inst{4} = src{4}; // R: source register file.
  let Inst{3-0} = dst{3-0};
}

class SameFileRR<bits<7> Opcode, string Mnemonic, dag Outs, dag Ins>
    : Instruction {
  bits<16> Inst;
  bits<5> dst;
  bits<4> src;

  let Namespace = "TMS340";
  let Size = 2;
  let OutOperandList = Outs;
  let InOperandList = Ins;
  let AsmString = Mnemonic#"\t$src, $dst";
  let DecoderMethod = "decodeSameFileRegisters<false>";
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1; // Updates status flags.

  let Inst{15-9} = Opcode;
  let Inst{8-5} = src;
  let Inst{4-0} = dst; // Includes the shared register file bit.
}

class ArithRR<bits<7> Opcode, string Mnemonic>
    : SameFileRR<Opcode, Mnemonic, (outs GR32:$dst),
                 (ins GR32:$oldDst, GR32:$src)> {
  let Constraints = "$oldDst = $dst";
  let DecoderMethod = "decodeSameFileRegisters<true>";
}

def ADDrr : ArithRR<0b0100000, "ADD">;
def ADDCrr : ArithRR<0b0100001, "ADDC">;
def SUBrr : ArithRR<0b0100010, "SUB">;
def SUBBrr : ArithRR<0b0100011, "SUBB">;
def CMPrr : SameFileRR<0b0100100, "CMP", (outs),
                      (ins GR32:$dst, GR32:$src)>;

def MOVIWImm : Operand<i32> {
  let DecoderMethod = "decodeSignedImmediate<16>";
}

def MOVILImm : Operand<i32> {
  let DecoderMethod = "decodeSignedImmediate<32>";
}

class MOVIInst<int Bytes, Operand ImmOp, string Suffix> : Instruction {
  bits<5> dst;

  let Namespace = "TMS340";
  let Size = Bytes;
  let OutOperandList = (outs GR32:$dst);
  let InOperandList = (ins ImmOp:$imm);
  let AsmString = "MOVI\t$imm, $dst"#Suffix;
  let mayLoad = 0;
  let mayStore = 0;
  let hasSideEffects = 1; // Updates status flags.
}

def MOVIW : MOVIInst<4, MOVIWImm, ", W"> {
  bits<32> Inst;
  bits<16> imm;

  let Inst{31-16} = imm;
  let Inst{15-5} = 0b00001001110;
  let Inst{4-0} = dst;
}

def MOVIL : MOVIInst<6, MOVILImm, ""> {
  bits<48> Inst;
  bits<32> imm;

  let Inst{47-16} = imm;
  let Inst{15-5} = 0b00001001111;
  let Inst{4-0} = dst;
}

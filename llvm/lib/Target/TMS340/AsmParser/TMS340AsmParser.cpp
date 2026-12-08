//===-- TMS340AsmParser.cpp - TI assembly parser---------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/ADT/StringSwitch.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCParser/AsmLexer.h"
#include "llvm/MC/MCParser/MCAsmParser.h"
#include "llvm/MC/MCParser/MCParsedAsmOperand.h"
#include "llvm/MC/MCParser/MCTargetAsmParser.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/MathExtras.h"

using namespace llvm;

namespace {
class TMS340Operand : public MCParsedAsmOperand {
  MCOperand Value;
  StringRef Mnemonic;
  unsigned Opcode = 0;
  SMLoc Start, End;

public:
  TMS340Operand(MCOperand Value, SMLoc Start, SMLoc End);
  TMS340Operand(StringRef Mnemonic, SMLoc Start, unsigned Opcode);

  bool isToken() const override { return !Mnemonic.empty(); }
  bool isImm() const override { return Value.isImm(); }
  bool isReg() const override { return Value.isReg(); }
  bool isMem() const override { return false; }
  MCRegister getReg() const override { return Value.getReg(); }
  SMLoc getStartLoc() const override { return Start; }
  SMLoc getEndLoc() const override { return End; }
  void print(raw_ostream &OS, const MCAsmInfo &) const override;
  MCOperand getValue() const { return Value; }
  unsigned getOpcode() const { return Opcode; }
};

class TMS340AsmParser : public MCTargetAsmParser {
public:
  TMS340AsmParser(const MCSubtargetInfo &STI, MCAsmParser &,
                  const MCInstrInfo &MII);

private:
  bool parseRegister(MCRegister &Reg, SMLoc &Start, SMLoc &End) override;
  ParseStatus tryParseRegister(MCRegister &Reg, SMLoc &Start,
                               SMLoc &End) override;
  bool matchRegisterFiles(MCRegister &Src, SMRange SrcRange, MCRegister &Dst,
                          SMRange DstRange);
  bool parseMOVIWidth(SMLoc ImmLoc, int64_t &Imm, unsigned &Opcode);
  bool parseInstruction(ParseInstructionInfo &Info, StringRef Name,
                        SMLoc NameLoc, OperandVector &Operands) override;
  bool matchAndEmitInstruction(SMLoc IDLoc, unsigned &Opcode,
                               OperandVector &Operands, MCStreamer &Out,
                               uint64_t &ErrorInfo,
                               bool MatchingInlineAsm) override;
  void convertToMapAndConstraints(unsigned Kind,
                                  const OperandVector &Operands) override;
};
} // namespace

TMS340Operand::TMS340Operand(MCOperand Value, SMLoc Start, SMLoc End)
    : Value(Value), Start(Start), End(End) {}

TMS340Operand::TMS340Operand(StringRef Mnemonic, SMLoc Start, unsigned Opcode)
    : Mnemonic(Mnemonic), Opcode(Opcode), Start(Start),
      End(SMLoc::getFromPointer(Start.getPointer() + Mnemonic.size())) {}

void TMS340Operand::print(raw_ostream &OS, const MCAsmInfo &) const {
  if (isToken())
    OS << Mnemonic;
  else
    Value.print(OS);
}

TMS340AsmParser::TMS340AsmParser(const MCSubtargetInfo &STI,
                                 MCAsmParser &Parser, const MCInstrInfo &MII)
    : MCTargetAsmParser(STI, MII) {
  Parser.getLexer().setLexHexSuffixIntegers(true);
}

bool TMS340AsmParser::parseRegister(MCRegister &Reg, SMLoc &Start, SMLoc &End) {
  if (tryParseRegister(Reg, Start, End).isSuccess())
    return false;
  return Error(getParser().getTok().getLoc(), "expected TMS340 register");
}

ParseStatus TMS340AsmParser::tryParseRegister(MCRegister &Reg, SMLoc &Start,
                                              SMLoc &End) {
  MCAsmParser &Parser = getParser();
  const AsmToken &Token = Parser.getTok();
  if (Token.isNot(AsmToken::Identifier))
    return ParseStatus::NoMatch;

  StringRef Name = Token.getIdentifier();
  if (Name.equals_insensitive("A15"))
    Name = "SP";

  const MCRegisterInfo &MRI = *Parser.getContext().getRegisterInfo();
  for (MCRegister Candidate : MRI.getRegClass(TMS340::GR32RegClassID)) {
    if (Name.equals_insensitive(MRI.getName(Candidate))) {
      Reg = Candidate;
      Start = Token.getLoc();
      End = Token.getEndLoc();
      Parser.Lex();
      return ParseStatus::Success;
    }
  }
  return ParseStatus::NoMatch;
}

bool TMS340AsmParser::matchRegisterFiles(MCRegister &Src, SMRange SrcRange,
                                         MCRegister &Dst, SMRange DstRange) {
  const MCRegisterInfo &MRI = *getParser().getContext().getRegisterInfo();
  const unsigned SrcEncoding = MRI.getEncodingValue(Src);
  const unsigned DstEncoding = MRI.getEncodingValue(Dst);
  if (!((SrcEncoding ^ DstEncoding) & 0x10))
    return false;

  // A bare SP can use either file. A15 and B15 specify an encoding.
  auto IsUnqualifiedSP = [](MCRegister Reg, SMRange Range) {
    return Reg == TMS340::SP &&
           StringRef(Range.Start.getPointer(),
                     Range.End.getPointer() - Range.Start.getPointer())
               .equals_insensitive("SP");
  };
  if (IsUnqualifiedSP(Src, SrcRange))
    Src = TMS340::B15;
  else if (IsUnqualifiedSP(Dst, DstRange))
    Dst = TMS340::B15;
  else
    return Error(DstRange.Start, "register operands must be in the same file");
  return false;
}

bool TMS340AsmParser::parseMOVIWidth(SMLoc ImmLoc, int64_t &Imm,
                                     unsigned &Opcode) {
  if (!isInt<32>(Imm) && !isUInt<32>(Imm))
    return Error(ImmLoc, "MOVI immediate does not fit in 32 bits");

  if (!parseOptionalToken(AsmToken::Comma)) {
    Opcode = isInt<16>(Imm) ? TMS340::MOVIW : TMS340::MOVIL;
    return false;
  }

  MCAsmParser &Parser = getParser();
  const AsmToken &Token = Parser.getTok();
  if (Token.is(AsmToken::Identifier) &&
      Token.getIdentifier().equals_insensitive("W")) {
    Opcode = TMS340::MOVIW;
    if (!isInt<16>(Imm) &&
        Warning(ImmLoc, "MOVI immediate truncated to 16 bits"))
      return true;
    Imm = SignExtend64<16>(Imm);
  } else if (Token.is(AsmToken::Identifier) &&
             Token.getIdentifier().equals_insensitive("L")) {
    Opcode = TMS340::MOVIL;
    // TI's example MOVI 0FFFFh, A0, L loads 0FFFFFFFFh.
    if (isUInt<16>(Imm))
      Imm = SignExtend64<16>(Imm);
  } else {
    return Error(Token.getLoc(), "expected W or L after MOVI destination");
  }

  Parser.Lex();
  return false;
}

bool TMS340AsmParser::parseInstruction(ParseInstructionInfo &, StringRef Name,
                                       SMLoc NameLoc, OperandVector &Operands) {
  unsigned Opcode = StringSwitch<unsigned>(Name)
                        .CaseLower("ADD", TMS340::ADDrr)
                        .CaseLower("ADDC", TMS340::ADDCrr)
                        .CasesLower({"ADDK", "INC"}, TMS340::ADDK)
                        .CaseLower("SUB", TMS340::SUBrr)
                        .CaseLower("SUBB", TMS340::SUBBrr)
                        .CasesLower({"SUBK", "DEC"}, TMS340::SUBK)
                        .CaseLower("CMP", TMS340::CMPrr)
                        .CaseLower("MOVE", TMS340::MOVErr)
                        .CaseLower("MOVK", TMS340::MOVK)
                        .CaseLower("MOVI", TMS340::MOVIW)
                        .Default(0);
  if (!Opcode)
    return Error(NameLoc, "unrecognized instruction mnemonic");
  const bool IsMOVI = Opcode == TMS340::MOVIW;
  const bool HasCompactImm = Opcode == TMS340::MOVK || Opcode == TMS340::ADDK ||
                             Opcode == TMS340::SUBK;
  const bool IsIncDec =
      Name.equals_insensitive("INC") || Name.equals_insensitive("DEC");
  const bool HasRegSrc = !IsMOVI && !HasCompactImm;

  MCAsmParser &Parser = getParser();
  MCOperand Src;
  SMLoc SrcLoc = Parser.getTok().getLoc(), SrcEnd;
  if (IsIncDec) {
    Src = MCOperand::createImm(1);
    SrcLoc = SrcEnd = NameLoc;
  } else if (HasRegSrc) {
    MCRegister Reg;
    if (parseRegister(Reg, SrcLoc, SrcEnd))
      return true;
    Src = MCOperand::createReg(Reg);
  } else {
    int64_t Imm;
    if (Parser.parseAbsoluteExpression(Imm))
      return true;
    if (HasCompactImm && (Imm < 1 || Imm > 32))
      return Error(SrcLoc, "expected an immediate in the range [1, 32]");
    Src = MCOperand::createImm(Imm);
    SrcEnd = Parser.getTok().getLoc();
  }

  MCRegister Dst;
  SMLoc DstLoc, DstEnd;
  if ((!IsIncDec && Parser.parseComma()) || parseRegister(Dst, DstLoc, DstEnd))
    return true;
  if (HasRegSrc && Opcode != TMS340::MOVErr) {
    MCRegister Reg = Src.getReg();
    if (matchRegisterFiles(Reg, {SrcLoc, SrcEnd}, Dst, {DstLoc, DstEnd}))
      return true;
    Src = MCOperand::createReg(Reg);
  }
  if (IsMOVI) {
    int64_t Imm = Src.getImm();
    if (parseMOVIWidth(SrcLoc, Imm, Opcode))
      return true;
    Src = MCOperand::createImm(SignExtend64<32>(Imm));
  }
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(Src, SrcLoc, SrcEnd));
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createReg(Dst),
                                                     DstLoc, DstEnd));
  return false;
}

bool TMS340AsmParser::matchAndEmitInstruction(SMLoc IDLoc, unsigned &Opcode,
                                              OperandVector &Operands,
                                              MCStreamer &Out, uint64_t &,
                                              bool MatchingInlineAsm) {
  if (MatchingInlineAsm)
    return Error(IDLoc, "inline assembly matching is unsupported");
  MCInst Inst;
  const auto &Mnemonic = static_cast<const TMS340Operand &>(*Operands[0]);
  Opcode = Mnemonic.getOpcode();
  Inst.setOpcode(Opcode);
  Inst.setLoc(IDLoc);
  const MCOperand Dst =
      static_cast<const TMS340Operand &>(*Operands[2]).getValue();
  Inst.addOperand(Dst);
  if (MII.get(Opcode).getOperandConstraint(1, MCOI::TIED_TO) == 0)
    Inst.addOperand(Dst);
  Inst.addOperand(static_cast<const TMS340Operand &>(*Operands[1]).getValue());
  Out.emitInstruction(Inst, getSTI());
  return false;
}

void TMS340AsmParser::convertToMapAndConstraints(unsigned,
                                                 const OperandVector &) {
  llvm_unreachable("TMS340 does not support inline assembly matching");
}

extern "C" LLVM_EXTERNAL_VISIBILITY void LLVMInitializeTMS340AsmParser() {
  RegisterMCAsmParser<TMS340AsmParser> X(getTheTMS340Target());
}

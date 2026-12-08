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
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCParser/MCAsmParser.h"
#include "llvm/MC/MCParser/MCParsedAsmOperand.h"
#include "llvm/MC/MCParser/MCTargetAsmParser.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/TargetRegistry.h"

using namespace llvm;

namespace {
class TMS340Operand : public MCParsedAsmOperand {
  MCOperand Value;
  SMLoc Start, End;

public:
  TMS340Operand(MCOperand Value, SMLoc Start, SMLoc End);

  bool isToken() const override { return false; }
  bool isImm() const override { return Value.isImm(); }
  bool isReg() const override { return Value.isReg(); }
  bool isMem() const override { return false; }
  MCRegister getReg() const override { return Value.getReg(); }
  SMLoc getStartLoc() const override { return Start; }
  SMLoc getEndLoc() const override { return End; }
  void print(raw_ostream &OS, const MCAsmInfo &) const override;
  MCOperand getValue() const { return Value; }
};

class TMS340AsmParser : public MCTargetAsmParser {
public:
  TMS340AsmParser(const MCSubtargetInfo &STI, MCAsmParser &,
                  const MCInstrInfo &MII);

private:
  bool parseRegister(MCRegister &Reg, SMLoc &Start, SMLoc &End) override;
  ParseStatus tryParseRegister(MCRegister &Reg, SMLoc &Start,
                               SMLoc &End) override;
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

void TMS340Operand::print(raw_ostream &OS, const MCAsmInfo &) const {
  Value.print(OS);
}

TMS340AsmParser::TMS340AsmParser(const MCSubtargetInfo &STI, MCAsmParser &,
                                 const MCInstrInfo &MII)
    : MCTargetAsmParser(STI, MII) {}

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

bool TMS340AsmParser::parseInstruction(ParseInstructionInfo &, StringRef Name,
                                       SMLoc NameLoc, OperandVector &Operands) {
  if (!Name.equals_insensitive("MOVK"))
    return Error(NameLoc, "unrecognized instruction mnemonic");

  MCAsmParser &Parser = getParser();
  SMLoc ImmLoc = Parser.getTok().getLoc();
  int64_t Imm;
  if (Parser.parseAbsoluteExpression(Imm))
    return true;
  if (Imm < 1 || Imm > 32)
    return Error(ImmLoc, "expected an immediate in the range [1, 32]");

  SMLoc ImmEnd = Parser.getTok().getLoc();
  MCRegister Reg;
  SMLoc RegLoc, RegEnd;
  if (Parser.parseComma() || parseRegister(Reg, RegLoc, RegEnd) ||
      Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createReg(Reg),
                                                     RegLoc, RegEnd));
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createImm(Imm),
                                                     ImmLoc, ImmEnd));
  return false;
}

bool TMS340AsmParser::matchAndEmitInstruction(SMLoc IDLoc, unsigned &Opcode,
                                              OperandVector &Operands,
                                              MCStreamer &Out, uint64_t &,
                                              bool MatchingInlineAsm) {
  if (MatchingInlineAsm)
    return Error(IDLoc, "inline assembly matching is unsupported");
  MCInst Inst;
  Opcode = TMS340::MOVK;
  Inst.setOpcode(Opcode);
  Inst.setLoc(IDLoc);
  for (const auto &Operand : Operands)
    Inst.addOperand(static_cast<const TMS340Operand &>(*Operand).getValue());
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

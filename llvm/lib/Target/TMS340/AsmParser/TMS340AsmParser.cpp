//===-- TMS340AsmParser.cpp - TI assembly parser---------------------------===//
//------------------------------------------------===//
//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//===----------------------------------------------------------------------===//

#include "MCTargetDesc/TMS340COFFDebug.h"
#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TargetInfo/TMS340TargetInfo.h"
#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/APSInt.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/StringSwitch.h"
#include "llvm/ADT/Twine.h"
#include "llvm/BinaryFormat/ELF.h"
#include "llvm/MC/MCAssembler.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCInst.h"
#include "llvm/MC/MCInstrInfo.h"
#include "llvm/MC/MCObjectFileInfo.h"
#include "llvm/MC/MCParser/AsmLexer.h"
#include "llvm/MC/MCParser/MCAsmParser.h"
#include "llvm/MC/MCParser/MCAsmParserUtils.h"
#include "llvm/MC/MCParser/MCParsedAsmOperand.h"
#include "llvm/MC/MCParser/MCTargetAsmParser.h"
#include "llvm/MC/MCRegisterInfo.h"
#include "llvm/MC/MCSectionELF.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSubtargetInfo.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Support/raw_ostream.h"
#include <algorithm>
#include <optional>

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

  bool parseRegister(MCRegister &Reg, SMLoc &Start, SMLoc &End) override;
  ParseStatus tryParseRegister(MCRegister &Reg, SMLoc &Start,
                               SMLoc &End) override;
  void onEndOfFile() override;
  bool parsePrimaryExpr(const MCExpr *&Res, SMLoc &EndLoc) override;
  void onLabelParsed(MCSymbol *Sym) override;
  ParseStatus parseLabeledDirective(StringRef Label, SMLoc Loc) override;
  ParseStatus parseDirective(AsmToken DirectiveID) override;
  bool parseInstruction(ParseInstructionInfo &Info, StringRef Name,
                        SMLoc NameLoc, OperandVector &Operands) override;
  bool matchAndEmitInstruction(SMLoc IDLoc, unsigned &Opcode,
                               OperandVector &Operands, MCStreamer &Out,
                               uint64_t &ErrorInfo,
                               bool MatchingInlineAsm) override;
  void convertToMapAndConstraints(unsigned Kind,
                                  const OperandVector &Operands) override;

private:
  unsigned DefaultCoprocessorID = 0;
  // The MC layout stores bytes. These are the unused bits in the trailing
  // byte of a TI uninitialized section.
  struct BitTail {
    MCFragment *Fragment = nullptr;
    size_t Byte = 0;
    unsigned Available = 0;
  };
  DenseMap<MCSectionSubPair, BitTail> BitTails;
  DenseSet<MCSectionSubPair> SectionsWithUnalignedData;
  void prepareTIInstruction();

  MCRegister lookupRegister(StringRef Name);
  bool matchRegisterFiles(MCRegister &Src, SMRange SrcRange, MCRegister &Dst,
                          SMRange DstRange);
  enum class AddressUpdate { None, PostIncrement, PreDecrement };

  struct MoveOperand {
    MCOperand Value;
    SMRange Range;
    bool Indirect = false;
    AddressUpdate Update = AddressUpdate::None;
    MCOperand Offset;
    SMRange OffsetRange;
  };

  bool parseOptionalDisplacement(MCOperand &Offset, SMRange &Range);
  bool parseMoveOperand(MoveOperand &Operand);

  enum class PixelAddress { Register, Linear, XY };
  struct PixelOperand {
    MCRegister Reg;
    SMRange Range;
    PixelAddress Address;
  };
  bool parsePixelOperand(PixelOperand &Operand);
  bool parseOptionalFieldSelector(MCOperand &Field, SMRange &Range);
  bool parseBitAddress(MCOperand &Operand, SMRange &Range,
                       bool KeepExpression = false);
  bool parseRelativeTarget(MCOperand &Target, SMRange &Range);
  bool parseRelativeCall(StringRef Name, SMLoc NameLoc,
                         OperandVector &Operands);
  bool parsePCOffset(int64_t &Words, SMLoc &Start);
  bool parseLoopJump(StringRef Name, SMLoc NameLoc, unsigned Opcode,
                     OperandVector &Operands);
  bool parseRelativeJump(StringRef Name, SMLoc NameLoc,
                         OperandVector &Operands);
  bool parseAbsoluteControl(StringRef Name, SMLoc NameLoc, unsigned Opcode,
                            OperandVector &Operands);
  bool parseAbsoluteJump(StringRef Name, SMLoc NameLoc,
                         OperandVector &Operands);
  bool parseRegisterList(MCRegister &Pointer, SMRange PointerRange,
                         uint16_t &Registers);
  bool parseRegisterTransfer(StringRef Name, SMLoc NameLoc, unsigned Opcode,
                             OperandVector &Operands);
  bool parseTrap(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseEmulation(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseSubroutineReturn(StringRef Name, SMLoc NameLoc,
                             OperandVector &Operands);
  bool parseControlRegister(StringRef Name, SMLoc NameLoc, unsigned Opcode,
                            OperandVector &Operands);
  bool parseSetField(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseFieldRegister(StringRef Name, SMLoc NameLoc, unsigned Opcode,
                          OperandVector &Operands);
  bool parseSwapField(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseMove(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parsePixelTransfer(StringRef Name, SMLoc NameLoc,
                          OperandVector &Operands);
  bool parseGraphicsMode(StringRef &Mode);
  bool parseFill(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parsePixelBlockTransfer(StringRef Name, SMLoc NameLoc,
                               OperandVector &Operands);
  bool parseDrawLine(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseXYFill(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseBlockMove(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  bool parseVRAMWrite(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  struct CoprocessorOperand {
    int64_t Value;
    SMRange Range;
  };
  bool parseCoprocessorImmediate(StringRef Name, unsigned Width,
                                 CoprocessorOperand &Operand);
  bool parseCoprocessorCommand(CoprocessorOperand &Command,
                               CoprocessorOperand &ID,
                               bool *ForceLong = nullptr);
  bool parseCoprocessorExec(StringRef Name, SMLoc NameLoc,
                            OperandVector &Operands);
  bool parseFPURegister(CoprocessorOperand &Reg, bool AllowControl = false);
  bool parseFPUMove(StringRef Name, SMLoc NameLoc, OperandVector &Operands);
  enum class FPUArithmetic {
    Add = 0x01,
    Subtract = 0x03,
    Compare = 0x05,
    Multiply = 0x11,
    Divide = 0x13
  };
  bool parseFPUArithmetic(StringRef Name, SMLoc NameLoc,
                          OperandVector &Operands, FPUArithmetic Operation);
  enum class FPUConversionMode { BetweenFloats = 4, ToInteger, FromInteger };
  struct FPUConversion {
    FPUConversionMode Mode;
    bool Wide;
  };
  bool parseFPUConversion(StringRef Name, SMLoc NameLoc,
                          OperandVector &Operands, FPUConversion Conversion);
  bool parseCoprocessorStatus(StringRef Name, SMLoc NameLoc,
                              OperandVector &Operands);
  bool parseCoprocessorWrite(StringRef Name, SMLoc NameLoc,
                             OperandVector &Operands);
  bool parseCoprocessorRead(StringRef Name, SMLoc NameLoc,
                            OperandVector &Operands);
  bool parseCoprocessorReadPair(CoprocessorOperand &Command,
                                CoprocessorOperand &ID, bool &Wide);
  bool parseCoprocessorMemory(
      StringRef Name, SMLoc NameLoc, OperandVector &Operands,
      std::optional<CoprocessorOperand> FPURegister = std::nullopt);
  void appendCoprocessorImmediates(OperandVector &Operands,
                                   ArrayRef<CoprocessorOperand> Fields);
  enum class ExternalKind { Global, Def, Ref };
  struct ExternalDecl {
    ExternalKind Kind;
    SMLoc Loc;
  };
  DenseMap<MCSymbol *, ExternalDecl> ExternalDeclarations;
  bool parseExternal(ExternalKind Kind);
  SmallVector<TMS340::COFFDebugRecord, 0> DebugRecords;
  std::optional<size_t> PendingFunction, DebugFunction, DebugTag;
  SmallVector<size_t, 4> DebugBlocks;
  const MCExpr *getDebugLocation(SMLoc Loc);
  bool parseDebugNumber(uint16_t &Value, uint16_t Max = UINT16_MAX);
  bool parseDebugSymbol(TMS340::COFFDebugRecord &Record);
  bool parseDebugScope(TMS340::COFFDebugRecord &Record);
  ParseStatus parseDebugDirective(AsmToken Directive);
  bool parseEquate(StringRef Name);
  bool parseTIIntegerData(unsigned Size, StringRef Label = {}, SMLoc Loc = {});
  bool parseTIFloat(unsigned Size, StringRef Label = {}, SMLoc Loc = {});
  bool parseTIString(StringRef Label = {}, SMLoc Loc = {});
  bool parseTIStringLiteral(std::string &Data);
  MCSymbol *getNewTILabel(StringRef Name, SMLoc Loc);
  BitTail &getBitTail(MCStreamer &Out);
  void emitAbsoluteField(MCStreamer &Out, uint32_t Value, unsigned Width);
  void emitRelocatableField(MCStreamer &Out, const MCExpr *Value, SMLoc Loc);
  bool parseField(StringRef Label = {}, SMLoc Loc = {});
  bool parseTIAlignment(bool Cache, StringRef Label = {}, SMLoc Loc = {});
  void reserveBits(MCStreamer &Out, uint64_t Bits);
  bool parseBitReservation(bool LabelAtEnd, StringRef Label = {},
                           SMLoc Loc = {});
  bool parseBSS();
  bool parseSection();
  bool parseUsect(StringRef Name, SMLoc Loc);
  bool parseStorageSize(StringRef Name, SMLoc Loc, MCSection &Section);
  MCSectionELF *getTISection(StringRef Name, unsigned Type, SMLoc Loc);
  bool reserveStorage(MCSection &Section, StringRef Name, SMLoc Loc,
                      uint64_t Bits, Align Alignment);
  bool parseImmediateWidth(StringRef Name, SMLoc ImmLoc, int64_t &Imm,
                           unsigned LongOpcode, unsigned &Opcode,
                           bool Relocatable = false);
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

  const MCRegister Parsed = lookupRegister(Token.getIdentifier());
  if (!Parsed)
    return ParseStatus::NoMatch;

  Reg = Parsed;
  Start = Token.getLoc();
  End = Token.getEndLoc();
  Parser.Lex();
  return ParseStatus::Success;
}

MCRegister TMS340AsmParser::lookupRegister(StringRef Name) {
  if (Name.equals_insensitive("A15"))
    Name = "SP";

  const MCRegisterInfo &MRI = *getParser().getContext().getRegisterInfo();
  for (MCRegister Candidate : MRI.getRegClass(TMS340::GR32RegClassID))
    if (Name.equals_insensitive(MRI.getName(Candidate)))
      return Candidate;
  return MCRegister();
}

static bool isUnqualifiedSP(MCRegister Reg, SMRange Range) {
  // A bare SP can use either file. A15 and B15 specify an encoding.
  return Reg == TMS340::SP &&
         StringRef(Range.Start.getPointer(),
                   Range.End.getPointer() - Range.Start.getPointer())
             .equals_insensitive("SP");
}

bool TMS340AsmParser::matchRegisterFiles(MCRegister &Src, SMRange SrcRange,
                                         MCRegister &Dst, SMRange DstRange) {
  const MCRegisterInfo &MRI = *getParser().getContext().getRegisterInfo();
  const unsigned SrcEncoding = MRI.getEncodingValue(Src);
  const unsigned DstEncoding = MRI.getEncodingValue(Dst);
  if (!((SrcEncoding ^ DstEncoding) & 0x10))
    return false;

  if (isUnqualifiedSP(Src, SrcRange))
    Src = TMS340::B15;
  else if (isUnqualifiedSP(Dst, DstRange))
    Dst = TMS340::B15;
  else
    return Error(DstRange.Start, "register operands must be in the same file");
  return false;
}

bool TMS340AsmParser::parseOptionalDisplacement(MCOperand &Offset,
                                                SMRange &Range) {
  if (!parseOptionalToken(AsmToken::LParen))
    return false;
  MCAsmParser &Parser = getParser();
  SMLoc Start = Parser.getTok().getLoc();
  int64_t Value;
  if (Parser.parseAbsoluteExpression(Value))
    return true;
  if (!isInt<16>(Value))
    return Error(Start, "displacement does not fit in signed 16 bits");
  Range = {Start, Parser.getTok().getLoc()};
  if (Parser.parseRParen())
    return true;
  Offset = MCOperand::createImm(Value);
  return false;
}

bool TMS340AsmParser::parseBitAddress(MCOperand &Operand, SMRange &Range,
                                      bool KeepExpression) {
  MCAsmParser &Parser = getParser();
  SMLoc Start = Parser.getTok().getLoc();
  const MCExpr *Expr;
  if (Parser.parseExpression(Expr))
    return true;
  Range = {Start, Parser.getTok().getLoc()};
  int64_t Address;
  if (Expr->evaluateAsAbsolute(Address,
                               Parser.getStreamer().getAssemblerPtr())) {
    if (!isUInt<32>(Address))
      return Error(Start, "bit address does not fit in unsigned 32 bits");
    if (!KeepExpression) {
      Operand = MCOperand::createImm(Address);
      return false;
    }
  }
  Operand = MCOperand::createExpr(Expr);
  return false;
}

bool TMS340AsmParser::parseMoveOperand(MoveOperand &Operand) {
  MCAsmParser &Parser = getParser();
  if (parseOptionalToken(AsmToken::At))
    return parseBitAddress(Operand.Value, Operand.Range);

  const bool PreDecrement = parseOptionalToken(AsmToken::Minus);
  Operand.Indirect = parseOptionalToken(AsmToken::Star);
  if (PreDecrement && !Operand.Indirect)
    return Error(Parser.getTok().getLoc(), "expected '*' after '-'");
  MCRegister Reg;
  if (parseRegister(Reg, Operand.Range.Start, Operand.Range.End))
    return true;
  Operand.Value = MCOperand::createReg(Reg);
  if (!Operand.Indirect)
    return false;
  if (PreDecrement) {
    Operand.Update = AddressUpdate::PreDecrement;
    return false;
  }
  if (parseOptionalToken(AsmToken::Plus)) {
    Operand.Update = AddressUpdate::PostIncrement;
    return false;
  }
  return parseOptionalDisplacement(Operand.Offset, Operand.OffsetRange);
}

bool TMS340AsmParser::parseOptionalFieldSelector(MCOperand &Field,
                                                 SMRange &Range) {
  MCAsmParser &Parser = getParser();
  const bool HasSelector = parseOptionalToken(AsmToken::Comma);
  SMLoc Start = Parser.getTok().getLoc();
  int64_t Value = 0;
  if (HasSelector && Parser.parseAbsoluteExpression(Value))
    return true;
  if (!isUInt<1>(Value))
    return Error(Start, "field selector must be 0 or 1");
  Field = MCOperand::createImm(Value);
  Range = {Start, Parser.getTok().getLoc()};
  return false;
}

static unsigned getJumpCondition(StringRef Suffix) {
  return StringSwitch<unsigned>(Suffix)
      .CaseLower("UC", 0)
      .CaseLower("P", 1)
      .CaseLower("LS", 2)
      .CaseLower("HI", 3)
      .CaseLower("LT", 4)
      .CaseLower("GE", 5)
      .CaseLower("LE", 6)
      .CaseLower("GT", 7)
      .CaseLower("LO", 8)
      .CaseLower("HS", 9)
      .CaseLower("EQ", 10)
      .CaseLower("NE", 11)
      .CaseLower("V", 12)
      .CaseLower("NV", 13)
      .CaseLower("N", 14)
      .CaseLower("NN", 15)
      .CaseLower("YLE", 2)
      .CaseLower("YGT", 3)
      .CaseLower("XLE", 4)
      .CaseLower("XGT", 5)
      .CaseLower("C", 8)
      .CaseLower("B", 8)
      .CaseLower("YN", 8)
      .CaseLower("NC", 9)
      .CaseLower("NB", 9)
      .CaseLower("YNC", 9)
      .CaseLower("YNN", 9)
      .CaseLower("Z", 10)
      .CaseLower("YZ", 10)
      .CaseLower("NZ", 11)
      .CaseLower("YNZ", 11)
      .CaseLower("XN", 12)
      .CaseLower("XNN", 13)
      .CaseLower("XZ", 14)
      .CaseLower("XNZ", 15)
      .Default(16);
}

bool TMS340AsmParser::parsePCOffset(int64_t &Words, SMLoc &Start) {
  MCAsmParser &Parser = getParser();
  Start = Parser.getTok().getLoc();
  if (!parseOptionalToken(AsmToken::Dollar))
    return Error(Start, "expected a PC-relative target starting with '$'");
  int64_t Bits = 0;
  if ((Parser.getTok().is(AsmToken::Plus) ||
       Parser.getTok().is(AsmToken::Minus)) &&
      Parser.parseAbsoluteExpression(Bits))
    return true;
  if (Bits % 16)
    return Error(Start, "branch target must be aligned to 16 bits");
  Words = Bits / 16;
  return false;
}

bool TMS340AsmParser::parseRelativeTarget(MCOperand &Target, SMRange &Range) {
  if (!getParser().getTok().is(AsmToken::Dollar))
    return parseBitAddress(Target, Range, /*KeepExpression=*/true);
  int64_t Words;
  SMLoc Start;
  if (parsePCOffset(Words, Start))
    return true;
  Target = MCOperand::createImm(Words);
  Range = {Start, getParser().getTok().getLoc()};
  return false;
}

bool TMS340AsmParser::parseRelativeCall(StringRef Name, SMLoc NameLoc,
                                        OperandVector &Operands) {
  MCOperand Target;
  SMRange Range;
  if (parseRelativeTarget(Target, Range) || getParser().parseEOL())
    return true;
  if (Target.isImm()) {
    const int64_t Offset = Target.getImm() - 2;
    if (!isInt<16>(Offset))
      return Error(Range.Start,
                   "relative call displacement does not fit signed 16 bits");
    Target = MCOperand::createImm(Offset);
  }
  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::CALLR));
  Operands.push_back(
      std::make_unique<TMS340Operand>(Target, Range.Start, Range.End));
  return false;
}

bool TMS340AsmParser::parseLoopJump(StringRef Name, SMLoc NameLoc,
                                    unsigned Opcode, OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  MCRegister Counter;
  SMLoc RegStart, RegEnd;
  MCOperand Target;
  SMRange TargetRange;
  if (parseRegister(Counter, RegStart, RegEnd) || Parser.parseComma() ||
      parseRelativeTarget(Target, TargetRange))
    return true;
  const bool IsShort = Opcode == TMS340::DSJS;
  if (IsShort && parseOptionalToken(AsmToken::Comma)) {
    if (!Target.isImm() || Target.getImm() != 1 ||
        !Parser.getTok().is(AsmToken::Identifier) ||
        !Parser.getTok().getIdentifier().equals_insensitive("B"))
      return Error(Parser.getTok().getLoc(),
                   "expected 'B' for the backward zero displacement");
    Parser.Lex();
    Target = MCOperand::createImm(TMS340::DSJSBackwardZero);
  } else if (Target.isImm()) {
    const int64_t Offset = Target.getImm() - (IsShort ? 1 : 2);
    if (IsShort && (Offset < -31 || Offset > 31))
      return Error(TargetRange.Start,
                   "DSJS displacement must be between -31 and 31 words");
    if (!IsShort && !isInt<16>(Offset))
      return Error(TargetRange.Start,
                   "relative jump displacement does not fit signed 16 bits");
    Target = MCOperand::createImm(Offset);
  }
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(Target, TargetRange.Start,
                                                     TargetRange.End));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Counter), RegStart, RegEnd));
  return false;
}

bool TMS340AsmParser::parseRelativeJump(StringRef Name, SMLoc NameLoc,
                                        OperandVector &Operands) {
  const unsigned Condition = getJumpCondition(Name.drop_front(2));
  if (Condition == 16)
    return Error(NameLoc, "unknown jump condition");

  MCAsmParser &Parser = getParser();
  MCOperand Target;
  SMRange TargetRange;
  if (parseRelativeTarget(Target, TargetRange))
    return true;
  const bool ForceLong = parseOptionalToken(AsmToken::Comma);
  if (ForceLong) {
    if (!Parser.getTok().is(AsmToken::Identifier) ||
        !Parser.getTok().getIdentifier().equals_insensitive("L"))
      return Error(Parser.getTok().getLoc(),
                   "expected 'L' to select the long jump");
    Parser.Lex();
  }
  if (Parser.parseEOL())
    return true;

  unsigned Opcode = ForceLong ? TMS340::LongJumpOpcodes[Condition]
                              : TMS340::ShortJumpOpcodes[Condition];
  if (Target.isImm()) {
    const int64_t ShortOffset = Target.getImm() - 1;
    if (!ForceLong && ShortOffset == 0) {
      Operands.push_back(
          std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::NOP));
      return false;
    }
    const bool UseShort =
        !ForceLong && ShortOffset >= -127 && ShortOffset <= 127;
    const int64_t Offset = UseShort ? ShortOffset : Target.getImm() - 2;
    if (!isInt<16>(Offset)) {
      if (ForceLong)
        return Error(TargetRange.Start,
                     "relative jump displacement does not fit signed 16 bits");
      MCContext &Ctx = Parser.getContext();
      MCSymbol *Here = Ctx.createTempSymbol();
      Parser.getStreamer().emitLabel(Here, TargetRange.Start);
      const MCExpr *Base = MCSymbolRefExpr::create(Here, Ctx);
      const MCExpr *Bits = MCConstantExpr::create(Target.getImm() * 16, Ctx);
      Target = MCOperand::createExpr(
          MCBinaryExpr::createAdd(Base, Bits, Ctx, TargetRange.Start));
      Opcode = TMS340::AbsoluteJumpOpcodes[Condition];
    } else {
      Opcode = UseShort ? TMS340::ShortJumpOpcodes[Condition]
                        : TMS340::LongJumpOpcodes[Condition];
      Target = MCOperand::createImm(Offset);
    }
  }
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(Target, TargetRange.Start,
                                                     TargetRange.End));
  return false;
}

bool TMS340AsmParser::parseAbsoluteJump(StringRef Name, SMLoc NameLoc,
                                        OperandVector &Operands) {
  const unsigned Condition = getJumpCondition(Name.drop_front(2));
  if (Condition == 16)
    return Error(NameLoc, "unknown jump condition");
  return parseAbsoluteControl(Name, NameLoc,
                              TMS340::AbsoluteJumpOpcodes[Condition], Operands);
}

bool TMS340AsmParser::parseAbsoluteControl(StringRef Name, SMLoc NameLoc,
                                           unsigned Opcode,
                                           OperandVector &Operands) {
  MCOperand Address;
  SMRange Range;
  if (parseBitAddress(Address, Range) || getParser().parseEOL())
    return true;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(
      std::make_unique<TMS340Operand>(Address, Range.Start, Range.End));
  return false;
}

bool TMS340AsmParser::parseRegisterList(MCRegister &Pointer,
                                        SMRange PointerRange,
                                        uint16_t &Registers) {
  const MCRegisterInfo &MRI = *getParser().getContext().getRegisterInfo();
  const unsigned PointerEncoding = MRI.getEncodingValue(Pointer);
  std::optional<unsigned> File;
  if (!isUnqualifiedSP(Pointer, PointerRange))
    File = PointerEncoding & 0x10;

  Registers = 0;
  do {
    MCRegister Reg;
    SMRange Range;
    if (parseRegister(Reg, Range.Start, Range.End))
      return true;
    const unsigned Encoding = MRI.getEncodingValue(Reg);
    if (!isUnqualifiedSP(Reg, Range)) {
      const unsigned RegisterFile = Encoding & 0x10;
      if (File && *File != RegisterFile)
        return Error(
            Range.Start,
            "pointer and register list must use the same register file");
      File = RegisterFile;
    }
    const unsigned Index = Encoding & 0xf;
    if (Index == (PointerEncoding & 0xf))
      return Error(Range.Start,
                   "register list cannot include its pointer register");
    const unsigned Bit = 1u << Index;
    if (Registers & Bit)
      return Error(Range.Start, "duplicate register in list");
    Registers |= Bit;
  } while (parseOptionalToken(AsmToken::Comma));

  if (Pointer == TMS340::SP && File == 0x10u)
    Pointer = TMS340::B15;
  return false;
}

bool TMS340AsmParser::parseRegisterTransfer(StringRef Name, SMLoc NameLoc,
                                            unsigned Opcode,
                                            OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  MCRegister Pointer;
  SMRange PointerRange;
  if (parseRegister(Pointer, PointerRange.Start, PointerRange.End))
    return true;

  uint16_t Mask = 0xffff;
  SMLoc MaskStart = Parser.getTok().getLoc();
  if (parseOptionalToken(AsmToken::Comma)) {
    MaskStart = Parser.getTok().getLoc();
    const AsmToken &Token = Parser.getTok();
    if (Token.is(AsmToken::Integer) || Token.is(AsmToken::Minus) ||
        Token.is(AsmToken::Plus) || Token.is(AsmToken::LParen)) {
      int64_t RawMask;
      if (Parser.parseAbsoluteExpression(RawMask))
        return true;
      if (!isUInt<16>(RawMask))
        return Error(MaskStart, "register mask must fit in unsigned 16 bits");
      Mask = RawMask;
    } else {
      if (parseRegisterList(Pointer, PointerRange, Mask))
        return true;
      if (Opcode == TMS340::MMTM)
        Mask = reverseBits(Mask);
    }
  }
  SMLoc MaskEnd = Parser.getTok().getLoc();
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createImm(Mask),
                                                     MaskStart, MaskEnd));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Pointer), PointerRange.Start, PointerRange.End));
  return false;
}

bool TMS340AsmParser::parseTrap(StringRef Name, SMLoc NameLoc,
                                OperandVector &Operands) {
  const bool IsLong = Name.equals_insensitive("TRAPL");
  if (IsLong && !getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  SMLoc Start = Parser.getTok().getLoc();
  int64_t Level;
  if (Parser.parseAbsoluteExpression(Level))
    return true;
  if (IsLong && !isInt<16>(Level))
    return Error(Start, "long trap selector must be between -32768 and 32767");
  if (!IsLong && !isUInt<5>(Level))
    return Error(Start, "trap selector must be between 0 and 31");
  SMLoc End = Parser.getTok().getLoc();
  if (Parser.parseEOL())
    return true;

  unsigned Opcode = TMS340::TRAPL;
  if (!IsLong)
    Opcode = Level ? TMS340::TRAP : TMS340::TRAP0;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  if (Opcode != TMS340::TRAP0)
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createImm(Level), Start, End));
  return false;
}

bool TMS340AsmParser::parseEmulation(StringRef Name, SMLoc NameLoc,
                                     OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  const bool HasCount = getSTI().hasFeature(TMS340::FeatureTMS34020);
  SMLoc Start = Parser.getTok().getLoc();
  int64_t Count;
  if (HasCount) {
    if (Parser.parseAbsoluteExpression(Count))
      return true;
    if (!isUInt<5>(Count))
      return Error(Start, "emulation count must be between 0 and 31");
  }
  SMLoc End = Parser.getTok().getLoc();
  if (Parser.parseEOL())
    return true;

  const unsigned Opcode = HasCount ? TMS340::EMU20 : TMS340::EMU10;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  if (HasCount)
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createImm(Count), Start, End));
  return false;
}

bool TMS340AsmParser::parseSubroutineReturn(StringRef Name, SMLoc NameLoc,
                                            OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  SMLoc Start = Parser.getTok().getLoc();
  int64_t Cleanup = 0;
  if (Parser.getTok().isNot(AsmToken::EndOfStatement) &&
      Parser.getTok().isNot(AsmToken::Eof) &&
      Parser.parseAbsoluteExpression(Cleanup))
    return true;
  if (!isUInt<5>(Cleanup))
    return Error(Start, "return cleanup count must be between 0 and 31 words");
  SMLoc End = Parser.getTok().getLoc();
  if (Parser.parseEOL())
    return true;

  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::RETS));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createImm(Cleanup), Start, End));
  return false;
}

bool TMS340AsmParser::parseControlRegister(StringRef Name, SMLoc NameLoc,
                                           unsigned Opcode,
                                           OperandVector &Operands) {
  MCRegister Reg;
  SMLoc Start, End;
  if (parseRegister(Reg, Start, End) || getParser().parseEOL())
    return true;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(
      std::make_unique<TMS340Operand>(MCOperand::createReg(Reg), Start, End));
  return false;
}

bool TMS340AsmParser::parseSetField(StringRef Name, SMLoc NameLoc,
                                    OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  SMLoc SizeLoc = Parser.getTok().getLoc();
  int64_t Size;
  if (Parser.parseAbsoluteExpression(Size))
    return true;
  if (Size < 1 || Size > 32)
    return Error(SizeLoc, "field size must be between 1 and 32");
  SMLoc SizeEnd = Parser.getTok().getLoc();
  if (Parser.parseComma())
    return true;

  SMLoc ExtensionLoc = Parser.getTok().getLoc();
  int64_t Extension;
  if (Parser.parseAbsoluteExpression(Extension))
    return true;
  if (!isUInt<1>(Extension))
    return Error(ExtensionLoc, "field extension must be 0 or 1");
  SMLoc ExtensionEnd = Parser.getTok().getLoc();
  MCOperand Field;
  SMRange FieldRange;
  if (parseOptionalFieldSelector(Field, FieldRange) || Parser.parseEOL())
    return true;

  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::SETF));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createImm(Extension), ExtensionLoc, ExtensionEnd));
  Operands.push_back(
      std::make_unique<TMS340Operand>(Field, FieldRange.Start, FieldRange.End));
  // The matcher emits the last parsed operand first.
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createImm(Size),
                                                     SizeLoc, SizeEnd));
  return false;
}

bool TMS340AsmParser::parseFieldRegister(StringRef Name, SMLoc NameLoc,
                                         unsigned Opcode,
                                         OperandVector &Operands) {
  MCRegister Reg;
  SMLoc RegLoc, RegEnd;
  MCOperand Field;
  SMRange FieldRange;
  if (parseRegister(Reg, RegLoc, RegEnd) ||
      parseOptionalFieldSelector(Field, FieldRange) || getParser().parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(
      std::make_unique<TMS340Operand>(Field, FieldRange.Start, FieldRange.End));
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createReg(Reg),
                                                     RegLoc, RegEnd));
  return false;
}

bool TMS340AsmParser::parseSwapField(StringRef Name, SMLoc NameLoc,
                                     OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  if (!parseOptionalToken(AsmToken::Star))
    return Error(Parser.getTok().getLoc(), "expected '*' before SWAPF source");

  MCRegister Src, Dst;
  SMRange SrcRange, DstRange;
  if (parseRegister(Src, SrcRange.Start, SrcRange.End) || Parser.parseComma() ||
      parseRegister(Dst, DstRange.Start, DstRange.End) ||
      matchRegisterFiles(Src, SrcRange, Dst, DstRange))
    return true;

  if (parseOptionalToken(AsmToken::Comma)) {
    const SMLoc FieldLoc = Parser.getTok().getLoc();
    int64_t Field;
    if (Parser.parseAbsoluteExpression(Field))
      return true;
    if (Field != 0)
      return Error(FieldLoc, "SWAPF requires field selector 0");
  }
  if (Parser.parseEOL())
    return true;

  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::SWAPF));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Src), SrcRange.Start, SrcRange.End));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Dst), DstRange.Start, DstRange.End));
  return false;
}

bool TMS340AsmParser::parseMove(StringRef Name, SMLoc NameLoc,
                                OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  const bool IsByteMove = Name.equals_insensitive("MOVB");
  MoveOperand Src, Dst;
  if (parseMoveOperand(Src) || Parser.parseComma() || parseMoveOperand(Dst))
    return true;

  const bool SrcIsAddress = !Src.Value.isReg();
  const bool DstIsAddress = !Dst.Value.isReg();
  unsigned Opcode;
  if (!IsByteMove && (SrcIsAddress || DstIsAddress)) {
    if (SrcIsAddress && DstIsAddress)
      Opcode = TMS340::MOVEaa;
    else if (SrcIsAddress && Dst.Update == AddressUpdate::PostIncrement)
      Opcode = TMS340::MOVEamp;
    else if (Src.Indirect || Dst.Indirect)
      return Error(NameLoc, "MOVE addressing mode is unsupported");
    else
      Opcode = SrcIsAddress ? TMS340::MOVEar : TMS340::MOVEra;
  } else if (!IsByteMove) {
    const unsigned Update =
        static_cast<unsigned>(Src.Indirect ? Src.Update : Dst.Update);
    if (Src.Offset.isValid() || Dst.Offset.isValid()) {
      if (!Src.Indirect || !Dst.Indirect)
        Opcode = Src.Indirect ? TMS340::MOVEmor : TMS340::MOVErmo;
      else if (Src.Offset.isValid() && Dst.Offset.isValid())
        Opcode = TMS340::MOVEmomo;
      else if (Src.Offset.isValid() &&
               Dst.Update == AddressUpdate::PostIncrement)
        Opcode = TMS340::MOVEmomp;
      else
        return Error(NameLoc, "MOVE displaced copies require two offsets or a "
                              "source offset and a postincrement destination");
    } else if (Src.Indirect && Dst.Indirect) {
      if (Src.Update != Dst.Update)
        return Error(NameLoc,
                     "MOVE indirect copies require matching address updates");
      constexpr unsigned Opcodes[] = {TMS340::MOVEmm, TMS340::MOVEmpmp,
                                      TMS340::MOVEmdmd};
      Opcode = Opcodes[Update];
    } else if (Src.Indirect) {
      constexpr unsigned Opcodes[] = {TMS340::MOVEmr, TMS340::MOVEmpr,
                                      TMS340::MOVEmdr};
      Opcode = Opcodes[Update];
    } else if (Dst.Indirect) {
      constexpr unsigned Opcodes[] = {TMS340::MOVErm, TMS340::MOVErmp,
                                      TMS340::MOVErmd};
      Opcode = Opcodes[Update];
    } else {
      Opcode = TMS340::MOVErr;
    }
  } else if (Src.Update != AddressUpdate::None ||
             Dst.Update != AddressUpdate::None) {
    return Error(NameLoc,
                 "MOVB does not support postincrement or predecrement");
  } else if (SrcIsAddress && DstIsAddress) {
    Opcode = TMS340::MOVBaa;
  } else if (SrcIsAddress || DstIsAddress) {
    if (Src.Indirect || Dst.Indirect)
      return Error(
          NameLoc,
          "MOVB with an absolute address requires a direct register operand");
    Opcode = SrcIsAddress ? TMS340::MOVBar : TMS340::MOVBra;
  } else if (Src.Indirect && Dst.Indirect) {
    if (Src.Offset.isValid() != Dst.Offset.isValid())
      return Error(Src.Offset.isValid() ? Dst.Range.Start : Src.Range.Start,
                   "MOVB displaced copies require an offset on each operand");
    Opcode = Src.Offset.isValid() ? TMS340::MOVBmomo : TMS340::MOVBmm;
  } else if (Src.Indirect) {
    Opcode = Src.Offset.isValid() ? TMS340::MOVBmor : TMS340::MOVBmr;
  } else if (Dst.Indirect) {
    Opcode = Dst.Offset.isValid() ? TMS340::MOVBrmo : TMS340::MOVBrm;
  } else {
    return Error(Dst.Range.Start, "MOVB requires a memory operand");
  }

  if (Opcode != TMS340::MOVErr && Src.Value.isReg() && Dst.Value.isReg()) {
    MCRegister SrcReg = Src.Value.getReg(), DstReg = Dst.Value.getReg();
    if (matchRegisterFiles(SrcReg, Src.Range, DstReg, Dst.Range))
      return true;
    Src.Value = MCOperand::createReg(SrcReg);
    Dst.Value = MCOperand::createReg(DstReg);
  }
  MCOperand Field;
  SMRange FieldRange;
  if (!IsByteMove && Opcode != TMS340::MOVErr &&
      parseOptionalFieldSelector(Field, FieldRange))
    return true;
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(Src.Value, Src.Range.Start,
                                                     Src.Range.End));
  if (Src.Offset.isValid())
    Operands.push_back(std::make_unique<TMS340Operand>(
        Src.Offset, Src.OffsetRange.Start, Src.OffsetRange.End));
  if (Dst.Offset.isValid())
    Operands.push_back(std::make_unique<TMS340Operand>(
        Dst.Offset, Dst.OffsetRange.Start, Dst.OffsetRange.End));
  if (Field.isValid())
    Operands.push_back(std::make_unique<TMS340Operand>(Field, FieldRange.Start,
                                                       FieldRange.End));
  Operands.push_back(std::make_unique<TMS340Operand>(Dst.Value, Dst.Range.Start,
                                                     Dst.Range.End));
  return false;
}

bool TMS340AsmParser::parsePixelOperand(PixelOperand &Operand) {
  const bool Indirect = parseOptionalToken(AsmToken::Star);
  Operand.Address = Indirect ? PixelAddress::Linear : PixelAddress::Register;
  MCAsmParser &Parser = getParser();
  const AsmToken &Token = Parser.getTok();
  if (Token.is(AsmToken::Identifier)) {
    StringRef Name = Token.getIdentifier();
    if (Name.consume_back_insensitive(".XY")) {
      if (!Indirect)
        return Error(Token.getLoc(), "'.XY' requires an indirect PIXT operand");
      Operand.Reg = lookupRegister(Name);
      if (!Operand.Reg)
        return Error(Token.getLoc(), "expected TMS340 register");
      // Keep the suffix out of the range used to identify a bare SP.
      Operand.Range = {Token.getLoc(),
                       SMLoc::getFromPointer(Name.data() + Name.size())};
      Operand.Address = PixelAddress::XY;
      Parser.Lex();
      return false;
    }
  }
  return parseRegister(Operand.Reg, Operand.Range.Start, Operand.Range.End);
}

bool TMS340AsmParser::parsePixelTransfer(StringRef Name, SMLoc NameLoc,
                                         OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  PixelOperand Src, Dst;
  if (parsePixelOperand(Src) || Parser.parseComma() || parsePixelOperand(Dst))
    return true;

  // Rows and columns follow PixelAddress order: register, linear, XY.
  static constexpr unsigned Opcodes[3][3] = {
      {0, TMS340::PIXTrm, TMS340::PIXTrxy},
      {TMS340::PIXTmr, TMS340::PIXTmm, 0},
      {TMS340::PIXTxyr, 0, TMS340::PIXTxyxy},
  };
  const unsigned Opcode = Opcodes[static_cast<unsigned>(Src.Address)]
                                 [static_cast<unsigned>(Dst.Address)];
  if (Src.Address == PixelAddress::Register &&
      Dst.Address == PixelAddress::Register)
    return Error(Dst.Range.Start,
                 "PIXT requires at least one indirect operand");
  if (!Opcode)
    return Error(Dst.Range.Start, "unsupported PIXT addressing combination");
  if (matchRegisterFiles(Src.Reg, Src.Range, Dst.Reg, Dst.Range) ||
      Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Src.Reg), Src.Range.Start, Src.Range.End));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Dst.Reg), Dst.Range.Start, Dst.Range.End));
  return false;
}

bool TMS340AsmParser::parseGraphicsMode(StringRef &Mode) {
  MCAsmParser &Parser = getParser();
  const AsmToken &Token = Parser.getTok();
  if (Token.isNot(AsmToken::Identifier))
    return Error(Token.getLoc(), "expected a graphics address mode");
  Mode = Token.getIdentifier();
  Parser.Lex();
  return false;
}

bool TMS340AsmParser::parseFill(StringRef Name, SMLoc NameLoc,
                                OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  const SMLoc ModeLoc = Parser.getTok().getLoc();
  StringRef Mode;
  if (parseGraphicsMode(Mode))
    return true;
  const unsigned Opcode = StringSwitch<unsigned>(Mode)
                              .CaseLower("L", TMS340::FILLL)
                              .CaseLower("XY", TMS340::FILLXY)
                              .Default(0);
  if (!Opcode)
    return Error(ModeLoc, "FILL mode must be L or XY");
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  return false;
}

bool TMS340AsmParser::parsePixelBlockTransfer(StringRef Name, SMLoc NameLoc,
                                              OperandVector &Operands) {
  MCAsmParser &Parser = getParser();
  const SMLoc SrcLoc = Parser.getTok().getLoc();
  StringRef Src, Dst;
  if (parseGraphicsMode(Src))
    return true;
  struct DestinationOpcodes {
    unsigned Linear;
    unsigned XY;
  };
  const auto Opcodes =
      StringSwitch<DestinationOpcodes>(Src)
          .CaseLower("L", {TMS340::PIXBLTLL, TMS340::PIXBLTLXY})
          .CaseLower("B", {TMS340::PIXBLTBL, TMS340::PIXBLTBXY})
          .CaseLower("XY", {TMS340::PIXBLTXYL, TMS340::PIXBLTXYXY})
          .Default({0, 0});
  if (!Opcodes.Linear)
    return Error(SrcLoc, "invalid PIXBLT source mode");
  if (Parser.parseComma())
    return true;
  const SMLoc DstLoc = Parser.getTok().getLoc();
  if (parseGraphicsMode(Dst))
    return true;
  unsigned Opcode;
  if (Dst.equals_insensitive("M")) {
    if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
      return Error(NameLoc, "instruction requires: TMS34020");
    if (!Src.equals_insensitive("L"))
      return Error(SrcLoc, "masked PIXBLT requires a linear source");
    if (Parser.parseComma())
      return true;
    const SMLoc MaskedDstLoc = Parser.getTok().getLoc();
    if (parseGraphicsMode(Dst))
      return true;
    if (!Dst.equals_insensitive("L"))
      return Error(MaskedDstLoc, "masked PIXBLT requires a linear destination");
    Opcode = TMS340::PIXBLTLML;
  } else {
    Opcode = StringSwitch<unsigned>(Dst)
                 .CaseLower("L", Opcodes.Linear)
                 .CaseLower("XY", Opcodes.XY)
                 .Default(0);
  }
  if (!Opcode)
    return Error(DstLoc, "invalid PIXBLT destination mode");
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  return false;
}

bool TMS340AsmParser::parseDrawLine(StringRef Name, SMLoc NameLoc,
                                    OperandVector &Operands) {
  const bool Fast = Name.equals_insensitive("FLINE");
  if (Fast && !getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  const SMLoc Start = Parser.getTok().getLoc();
  int64_t Algorithm = 0;
  if ((Fast || Parser.getTok().isNot(AsmToken::EndOfStatement)) &&
      Parser.parseAbsoluteExpression(Algorithm))
    return true;
  if (!isUInt<1>(Algorithm))
    return Error(Start, "line drawing algorithm must be 0 or 1");
  const SMLoc End = Parser.getTok().getLoc();
  if (Parser.parseEOL())
    return true;

  const unsigned Opcode = Fast ? TMS340::FLINE : TMS340::LINE;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createImm(Algorithm), Start, End));
  return false;
}

bool TMS340AsmParser::parseXYFill(StringRef Name, SMLoc NameLoc,
                                  OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  const bool Trapezoid = Name.equals_insensitive("TFILL");
  if (!Trapezoid || Parser.getTok().isNot(AsmToken::EndOfStatement)) {
    const SMLoc ModeLoc = Parser.getTok().getLoc();
    StringRef Mode;
    if (parseGraphicsMode(Mode))
      return true;
    if (!Mode.equals_insensitive("XY"))
      return Error(ModeLoc, "expected XY as the fill mode");
  }
  if (Parser.parseEOL())
    return true;

  const unsigned Opcode = Trapezoid ? TMS340::TFILLXY : TMS340::PFILLXY;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  return false;
}

bool TMS340AsmParser::parseBlockMove(StringRef Name, SMLoc NameLoc,
                                     OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  const SMLoc SrcLoc = Parser.getTok().getLoc();
  int64_t Src;
  if (Parser.parseAbsoluteExpression(Src))
    return true;
  if (!isUInt<1>(Src))
    return Error(SrcLoc, "BLMOVE source flag must be 0 or 1");
  const SMLoc SrcEnd = Parser.getTok().getLoc();
  if (Parser.parseComma())
    return true;

  const SMLoc DstLoc = Parser.getTok().getLoc();
  int64_t Dst;
  if (Parser.parseAbsoluteExpression(Dst))
    return true;
  if (!isUInt<1>(Dst))
    return Error(DstLoc, "BLMOVE destination flag must be 0 or 1");
  const SMLoc DstEnd = Parser.getTok().getLoc();
  if (Parser.parseEOL())
    return true;

  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::BLMOVE));
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createImm(Src),
                                                     SrcLoc, SrcEnd));
  Operands.push_back(std::make_unique<TMS340Operand>(MCOperand::createImm(Dst),
                                                     DstLoc, DstEnd));
  return false;
}

bool TMS340AsmParser::parseVRAMWrite(StringRef Name, SMLoc NameLoc,
                                     OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  const bool Transfer = Name.equals_insensitive("VBLT");
  StringRef Mode;
  if (Transfer) {
    const SMLoc SrcLoc = Parser.getTok().getLoc();
    if (parseGraphicsMode(Mode))
      return true;
    if (!Mode.equals_insensitive("B"))
      return Error(SrcLoc, "VBLT requires B as the source mode");
    if (Parser.parseComma())
      return true;
  }
  const SMLoc DstLoc = Parser.getTok().getLoc();
  if (parseGraphicsMode(Mode))
    return true;
  if (!Mode.equals_insensitive("L"))
    return Error(DstLoc, "VRAM write requires L as the destination mode");
  if (Parser.parseEOL())
    return true;

  const unsigned Opcode = Transfer ? TMS340::VBLTBL : TMS340::VFILLL;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  return false;
}

bool TMS340AsmParser::parseCoprocessorImmediate(StringRef Name, unsigned Width,
                                                CoprocessorOperand &Operand) {
  MCAsmParser &Parser = getParser();
  const SMLoc Start = Parser.getTok().getLoc();
  if (Parser.parseAbsoluteExpression(Operand.Value))
    return true;
  if (!isUIntN(Width, Operand.Value))
    return Error(Start, Twine(Name) + " must be between 0 and " +
                            Twine((1U << Width) - 1));
  Operand.Range = {Start, Parser.getTok().getLoc()};
  return false;
}

bool TMS340AsmParser::parseCoprocessorCommand(CoprocessorOperand &Command,
                                              CoprocessorOperand &ID,
                                              bool *ForceLong) {
  if (parseCoprocessorImmediate("coprocessor command", 21, Command))
    return true;

  MCAsmParser &Parser = getParser();
  const SMLoc IDLoc = Parser.getTok().getLoc();
  ID = {DefaultCoprocessorID, {IDLoc, IDLoc}};
  if (!parseOptionalToken(AsmToken::Comma))
    return false;

  const auto IsLongMarker = [&] {
    const AsmToken &Token = Parser.getTok();
    return Token.is(AsmToken::Identifier) &&
           Token.getIdentifier().equals_insensitive("L");
  };
  if (!ForceLong || !IsLongMarker()) {
    if (parseCoprocessorImmediate("coprocessor ID", 3, ID))
      return true;
    if (!ForceLong || !parseOptionalToken(AsmToken::Comma))
      return false;
  }
  if (!IsLongMarker())
    return Error(Parser.getTok().getLoc(), "expected L as the CEXEC length");
  *ForceLong = true;
  Parser.Lex();
  return false;
}

bool TMS340AsmParser::parseCoprocessorExec(StringRef Name, SMLoc NameLoc,
                                           OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  CoprocessorOperand Size, Command, ID;
  bool ForceLong = false;
  if (parseCoprocessorImmediate("coprocessor size", 1, Size) ||
      Parser.parseComma() || parseCoprocessorCommand(Command, ID, &ForceLong) ||
      Parser.parseEOL())
    return true;

  const unsigned Opcode =
      ForceLong || (Command.Value & 0xc0) ? TMS340::CEXECL : TMS340::CEXECS;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  appendCoprocessorImmediates(Operands, {Size, Command, ID});
  return false;
}

static std::optional<unsigned> lookupFPURegister(StringRef Name,
                                                 bool AllowControl) {
  if (Name.size() == 3 && Name[2] >= '0' && Name[2] <= '9') {
    if (Name.starts_with_insensitive("RA"))
      return Name[2] - '0';
    if (Name.starts_with_insensitive("RB"))
      return 0x10 + Name[2] - '0';
  }
  if (Name.equals_insensitive("C"))
    return 0x0a;
  if (Name.equals_insensitive("CT"))
    return 0x0b;
  if (!AllowControl)
    return std::nullopt;

  // TI Handbook, Table 4-3.
  return StringSwitch<std::optional<unsigned>>(Name)
      .CaseLower("STATUS", 0x0c)
      .CaseLower("CONFIG", 0x0d)
      .CaseLower("COUNTX", 0x0e)
      .CaseLower("COUNTY", 0x0f)
      .CaseLower("VECTOR", 0x1a)
      .CaseLower("MCADDR", 0x1b)
      .CaseLower("SUBADD0", 0x1c)
      .CaseLower("SUBADD1", 0x1d)
      .CaseLower("IRAREG", 0x1e)
      .CaseLower("MINMAX", 0x1f)
      .CaseLower("LOOPCT", 0x1f)
      .Default(std::nullopt);
}

static bool isFPUFeedbackRegister(unsigned Register) {
  return Register == 0x0a || Register == 0x0b;
}

bool TMS340AsmParser::parseFPURegister(CoprocessorOperand &Reg,
                                       bool AllowControl) {
  MCAsmParser &Parser = getParser();
  const AsmToken &Token = Parser.getTok();
  if (Token.is(AsmToken::Identifier)) {
    if (auto Register =
            lookupFPURegister(Token.getIdentifier(), AllowControl)) {
      Reg = {*Register, {Token.getLoc(), Token.getEndLoc()}};
      Parser.Lex();
      return false;
    }
  }
  return Error(Token.getLoc(), "expected TMS34082 register");
}

bool TMS340AsmParser::parseFPUArithmetic(StringRef Name, SMLoc NameLoc,
                                         OperandVector &Operands,
                                         FPUArithmetic Operation) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  auto &Parser = getParser();
  const bool Compare = Operation == FPUArithmetic::Compare;
  const bool Double = Name.ends_with_insensitive("D");
  MCRegister HostA, HostB;
  SMRange HostARange, HostBRange;
  const bool Load =
      Operation == FPUArithmetic::Add &&
      tryParseRegister(HostA, HostARange.Start, HostARange.End).isSuccess();
  if (Load) {
    if (Double)
      return Error(NameLoc, "ADDD does not support loading two host registers");
    if (Parser.parseComma() ||
        parseRegister(HostB, HostBRange.Start, HostBRange.End) ||
        Parser.parseComma())
      return true;
  }

  CoprocessorOperand SrcA, SrcB, Dst{0, {}};
  if (parseFPURegister(SrcA) || Parser.parseComma() || parseFPURegister(SrcB) ||
      (!Compare && (Parser.parseComma() || parseFPURegister(Dst))) ||
      Parser.parseEOL())
    return true;

  const bool AIsFeedback = isFPUFeedbackRegister(SrcA.Value);
  const bool BIsFeedback = isFPUFeedbackRegister(SrcB.Value);
  if (Load && (AIsFeedback || BIsFeedback))
    return Error(AIsFeedback ? SrcA.Range.Start : SrcB.Range.Start,
                 "load-and-add cannot use C or CT as source registers");
  if (AIsFeedback && BIsFeedback && SrcA.Value != SrcB.Value)
    return Error(SrcB.Range.Start,
                 "cannot use both C and CT as source registers");
  if (!AIsFeedback && !BIsFeedback && !((SrcA.Value ^ SrcB.Value) & 0x10))
    return Error(SrcB.Range.Start,
                 "source registers must be in opposite FPU banks");

  // Short CEXEC uses fixed RA and RB fields. C and CT can use either
  // field. SUB selects its direction with a separate command bit.
  const bool FirstIsRB = SrcA.Value & 0x10;
  const bool Reverse = FirstIsRB || (!BIsFeedback && !(SrcB.Value & 0x10));
  if (Reverse) {
    const SMLoc Loc = FirstIsRB ? SrcA.Range.Start : SrcB.Range.Start;
    if (Operation == FPUArithmetic::Divide)
      return Error(Loc, "division requires the RA source before the RB source");
    if (Compare)
      return Error(Loc,
                   "comparison requires the RA source before the RB source");
  }
  const SMRange CommandRange = {SrcA.Range.Start,
                                Compare ? SrcB.Range.End : Dst.Range.End};
  if (Reverse) {
    std::swap(SrcA, SrcB);
    if (Load) {
      std::swap(HostA, HostB);
      std::swap(HostARange, HostBRange);
    }
  }
  const unsigned Selector =
      static_cast<unsigned>(Operation) | (Load ? 0x40 : 0) |
      (Operation == FPUArithmetic::Subtract && Reverse ? 0x04 : 0);
  const int64_t Command = ((SrcA.Value & 0xf) << 17) |
                          ((SrcB.Value & 0xf) << 13) | (Dst.Value << 8) |
                          Selector;
  const SMRange NameRange = {NameLoc, NameLoc};
  const unsigned Opcode = Load ? TMS340::CMOVGC2 : TMS340::CEXECS;
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  if (Load) {
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createReg(HostA), HostARange.Start, HostARange.End));
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createReg(HostB), HostBRange.Start, HostBRange.End));
  }
  appendCoprocessorImmediates(Operands, {{Double, NameRange},
                                         {Command, CommandRange},
                                         {DefaultCoprocessorID, NameRange}});
  return false;
}

bool TMS340AsmParser::parseFPUConversion(StringRef Name, SMLoc NameLoc,
                                         OperandVector &Operands,
                                         FPUConversion Conversion) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  CoprocessorOperand Src, Dst;
  if (parseFPURegister(Src) || Parser.parseComma() || parseFPURegister(Dst) ||
      Parser.parseEOL())
    return true;
  if (Src.Value & 0x10)
    return Error(Src.Range.Start, "conversion requires an RA source");
  if (Conversion.Mode == FPUConversionMode::FromInteger) {
    if (isFPUFeedbackRegister(Src.Value))
      return Error(Src.Range.Start, "integer conversion cannot use C or CT");
    if (isFPUFeedbackRegister(Dst.Value))
      return Error(Dst.Range.Start, "integer conversion cannot use C or CT");
  }

  // TI Handbook, pp. 7-65 to 7-83. The conversion mode uses the RB field.
  const int64_t Command = (Src.Value << 17) |
                          (static_cast<int64_t>(Conversion.Mode) << 13) |
                          (Dst.Value << 8) | 0x1f;
  const SMRange NameRange = {NameLoc, NameLoc};
  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::CEXECS));
  appendCoprocessorImmediates(Operands,
                              {{Conversion.Wide, NameRange},
                               {Command, {Src.Range.Start, Dst.Range.End}},
                               {DefaultCoprocessorID, NameRange}});
  return false;
}

bool TMS340AsmParser::parseFPUMove(StringRef Name, SMLoc NameLoc,
                                   OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  MCRegister Host, Second;
  SMRange HostRange, SecondRange;
  CoprocessorOperand FPU;
  const bool Wide = Name.equals_insensitive("MOVD");
  const auto IsMemoryOperand = [&] {
    const auto Kind = Parser.getTok().getKind();
    return Kind == AsmToken::Star || Kind == AsmToken::Minus ||
           Kind == AsmToken::At;
  };
  if (IsMemoryOperand())
    return parseCoprocessorMemory(Name, NameLoc, Operands);

  const bool ToFPU =
      tryParseRegister(Host, HostRange.Start, HostRange.End).isSuccess();
  if (ToFPU) {
    if (Parser.parseComma() ||
        (Wide && (parseRegister(Second, SecondRange.Start, SecondRange.End) ||
                  Parser.parseComma())) ||
        parseFPURegister(FPU, true))
      return true;
  } else {
    if (parseFPURegister(FPU, true) || Parser.parseComma())
      return true;
    if (IsMemoryOperand())
      return parseCoprocessorMemory(Name, NameLoc, Operands, FPU);
    if (parseRegister(Host, HostRange.Start, HostRange.End) ||
        (Wide && (Parser.parseComma() ||
                  parseRegister(Second, SecondRange.Start, SecondRange.End))))
      return true;
  }
  if (Parser.parseEOL())
    return true;
  if (isFPUFeedbackRegister(FPU.Value))
    return Error(FPU.Range.Start, Wide ? "MOVD cannot transfer C or CT"
                                       : "MOVF cannot transfer C or CT");

  // TI Handbook, pp. 7-118 to 7-121. Preserve the host register order.
  // The FPU's LOAD configuration bit controls which half comes first.
  const int64_t Command = (FPU.Value << 8) | (ToFPU ? 0x4d : 0x4f);
  const unsigned Opcode = ToFPU ? (Wide ? TMS340::CMOVGC2 : TMS340::CMOVGC1)
                                : (Wide ? TMS340::CMOVCG2 : TMS340::CMOVCG1);
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  auto HostOperand = std::make_unique<TMS340Operand>(
      MCOperand::createReg(Host), HostRange.Start, HostRange.End);
  if (ToFPU)
    Operands.push_back(std::move(HostOperand));
  if (Wide) {
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createReg(Second), SecondRange.Start, SecondRange.End));
    if (ToFPU)
      appendCoprocessorImmediates(Operands, {{1, {NameLoc, NameLoc}}});
  }
  appendCoprocessorImmediates(
      Operands,
      {{Command, FPU.Range}, {DefaultCoprocessorID, {NameLoc, NameLoc}}});
  if (!ToFPU)
    Operands.push_back(std::move(HostOperand));
  return false;
}

bool TMS340AsmParser::parseCoprocessorStatus(StringRef Name, SMLoc NameLoc,
                                             OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  const SMRange NameRange = {NameLoc, NameLoc};
  CoprocessorOperand Command{0x0c4e, NameRange};
  CoprocessorOperand ID{DefaultCoprocessorID, NameRange};
  if ((!Name.equals_insensitive("GETCST") &&
       parseCoprocessorCommand(Command, ID)) ||
      getParser().parseEOL())
    return true;

  Operands.push_back(
      std::make_unique<TMS340Operand>(Name, NameLoc, TMS340::CMOVCS));
  appendCoprocessorImmediates(Operands, {Command, ID});
  return false;
}

bool TMS340AsmParser::parseCoprocessorWrite(StringRef Name, SMLoc NameLoc,
                                            OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  MCRegister Src, Second;
  SMRange SrcRange, SecondRange;
  CoprocessorOperand Size, Command, ID;
  if (parseRegister(Src, SrcRange.Start, SrcRange.End) || Parser.parseComma())
    return true;
  bool HasSecond =
      tryParseRegister(Second, SecondRange.Start, SecondRange.End).isSuccess();
  if (HasSecond && (Parser.parseComma() ||
                    parseCoprocessorImmediate("coprocessor size", 1, Size) ||
                    Parser.parseComma()))
    return true;
  if (parseCoprocessorCommand(Command, ID) || Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(
      Name, NameLoc, HasSecond ? TMS340::CMOVGC2 : TMS340::CMOVGC1));
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Src), SrcRange.Start, SrcRange.End));
  if (HasSecond) {
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createReg(Second), SecondRange.Start, SecondRange.End));
    appendCoprocessorImmediates(Operands, {Size});
  }
  appendCoprocessorImmediates(Operands, {Command, ID});
  return false;
}

bool TMS340AsmParser::parseCoprocessorRead(StringRef Name, SMLoc NameLoc,
                                           OperandVector &Operands) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  MCRegister Dst, Second;
  SMRange DstRange, SecondRange;
  CoprocessorOperand Command, ID;
  if (parseRegister(Dst, DstRange.Start, DstRange.End) || Parser.parseComma())
    return true;
  bool Wide =
      tryParseRegister(Second, SecondRange.Start, SecondRange.End).isSuccess();
  if (Wide
          ? (Parser.parseComma() || parseCoprocessorReadPair(Command, ID, Wide))
          : parseCoprocessorCommand(Command, ID))
    return true;
  if (Parser.parseEOL())
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(
      Name, NameLoc, Wide ? TMS340::CMOVCG2 : TMS340::CMOVCG1));
  if (Wide)
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createReg(Second), SecondRange.Start, SecondRange.End));
  appendCoprocessorImmediates(Operands, {Command, ID});
  Operands.push_back(std::make_unique<TMS340Operand>(
      MCOperand::createReg(Dst), DstRange.Start, DstRange.End));
  return false;
}

bool TMS340AsmParser::parseCoprocessorReadPair(CoprocessorOperand &Command,
                                               CoprocessorOperand &ID,
                                               bool &Wide) {
  CoprocessorOperand First, Second;
  if (parseCoprocessorImmediate("coprocessor command", 21, First))
    return true;

  const SMLoc Loc = getParser().getTok().getLoc();
  ID = {DefaultCoprocessorID, {Loc, Loc}};
  Command = First;
  if (!parseOptionalToken(AsmToken::Comma))
    return false;
  if (parseCoprocessorImmediate("coprocessor command", 21, Second))
    return true;

  // With two fields, 0 or 1 in the first position is the size selector.
  const bool HasID = parseOptionalToken(AsmToken::Comma);
  if (HasID || First.Value <= 1) {
    if (First.Value > 1)
      return Error(First.Range.Start,
                   "coprocessor size must be between 0 and 1");
    Wide = First.Value == 1;
    Command = Second;
    return HasID && parseCoprocessorImmediate("coprocessor ID", 3, ID);
  }

  if (Second.Value > 7)
    return Error(Second.Range.Start, "coprocessor ID must be between 0 and 7");
  ID = Second;
  return false;
}

bool TMS340AsmParser::parseCoprocessorMemory(
    StringRef Name, SMLoc NameLoc, OperandVector &Operands,
    std::optional<CoprocessorOperand> FPURegister) {
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");

  MCAsmParser &Parser = getParser();
  MoveOperand Pointer;
  const SMLoc PointerLoc = Parser.getTok().getLoc();
  if (parseMoveOperand(Pointer))
    return true;
  if (Pointer.Update == AddressUpdate::None)
    return Error(PointerLoc, "expected postincrement or predecrement address");

  const bool NamedWide = Name.equals_insensitive("MOVD");
  const bool Named = NamedWide || Name.equals_insensitive("MOVF");
  const bool Load = Named ? !FPURegister : Name.equals_insensitive("CMOVMC");
  const bool Pre = Pointer.Update == AddressUpdate::PreDecrement;
  const SMRange NameRange = {NameLoc, NameLoc};
  CoprocessorOperand Count{1, NameRange}, Size{NamedWide, NameRange};
  CoprocessorOperand Command, ID;
  if (Named) {
    if (Load &&
        (Parser.parseComma() || parseFPURegister(FPURegister.emplace(), true)))
      return true;
    if (isFPUFeedbackRegister(FPURegister->Value))
      return Error(FPURegister->Range.Start,
                   NamedWide ? "MOVD cannot transfer C or CT"
                             : "MOVF cannot transfer C or CT");

    // TI Handbook, pp. 7-122 to 7-131.
    Command = {(FPURegister->Value << 8) | (Load ? 0x8d : 0x8f),
               FPURegister->Range};
    ID = {DefaultCoprocessorID, NameRange};
  } else if (Parser.parseComma()) {
    return true;
  }

  const bool HasCount = !Named || parseOptionalToken(AsmToken::Comma);
  const SMLoc CountLoc = Parser.getTok().getLoc();
  MCRegister CountReg;
  SMRange CountRange;
  const bool HasCountReg =
      HasCount && Load &&
      tryParseRegister(CountReg, CountRange.Start, CountRange.End).isSuccess();
  if (HasCountReg && Pre)
    return Error(CountLoc, "register count requires postincrement addressing");
  if (HasCount && !HasCountReg) {
    if (Parser.parseAbsoluteExpression(Count.Value))
      return true;
    Count.Range = {CountLoc, Parser.getTok().getLoc()};
  }
  if (!Named && (Parser.parseComma() ||
                 parseCoprocessorImmediate("coprocessor size", 1, Size)))
    return true;

  const bool Wide = Size.Value == 1;
  const unsigned Limit = Wide ? 16 : 32;
  if (!HasCountReg && (Count.Value < 1 || Count.Value > Limit))
    return Error(CountLoc,
                 Twine("coprocessor transfer count must be between 1 and ") +
                     Twine(Limit));
  if ((!Named &&
       (Parser.parseComma() || parseCoprocessorCommand(Command, ID))) ||
      Parser.parseEOL())
    return true;

  constexpr unsigned Opcodes[2][2][2] = {
      {{TMS340::CMOVCMPost32, TMS340::CMOVCMPost64},
       {TMS340::CMOVCMPre32, TMS340::CMOVCMPre64}},
      {{TMS340::CMOVMCPost32, TMS340::CMOVMCPost64},
       {TMS340::CMOVMCPre32, TMS340::CMOVMCPre64}}};
  const unsigned Opcode =
      HasCountReg ? TMS340::CMOVMCReg : Opcodes[Load][Pre][Wide];
  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  if (HasCountReg) {
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createReg(CountReg), CountRange.Start, CountRange.End));
    appendCoprocessorImmediates(Operands, {Size, Command, ID});
  } else {
    appendCoprocessorImmediates(Operands, {Count, Command, ID});
  }
  Operands.push_back(std::make_unique<TMS340Operand>(
      Pointer.Value, Pointer.Range.Start, Pointer.Range.End));
  return false;
}

void TMS340AsmParser::appendCoprocessorImmediates(
    OperandVector &Operands, ArrayRef<CoprocessorOperand> Fields) {
  for (const CoprocessorOperand &Field : Fields)
    Operands.push_back(std::make_unique<TMS340Operand>(
        MCOperand::createImm(Field.Value), Field.Range.Start, Field.Range.End));
}

static unsigned getTIIntegerSize(StringRef Name) {
  return StringSwitch<unsigned>(Name)
      .Case(".byte", 1)
      .Case(".word", 2)
      .Case(".int", 4)
      .Case(".long", 4)
      .Default(0);
}

MCSymbol *TMS340AsmParser::getNewTILabel(StringRef Name, SMLoc Loc) {
  MCSymbol *Sym = getParser().getContext().getOrCreateSymbol(Name);
  if (Sym->isUndefined() && !Sym->isCommon() && !Sym->isVariable())
    return Sym;
  Error(Loc, Twine("symbol '") + Name + "' is already defined");
  return nullptr;
}

bool TMS340AsmParser::parseTIIntegerData(unsigned Size, StringRef Label,
                                         SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  if (Parser.checkForValidSection())
    return true;
  if (Size > 1) {
    Out.emitValueToAlignment(Align(2));
    SectionsWithUnalignedData.erase(Out.getCurrentSection());
  } else {
    SectionsWithUnalignedData.insert(Out.getCurrentSection());
  }
  if (!Label.empty()) {
    MCSymbol *Sym = getNewTILabel(Label, Loc);
    if (!Sym)
      return true;
    Out.emitLabel(Sym, Loc);
  }

  return Parser.parseMany([&]() {
    const SMLoc ExprLoc = Parser.getTok().getLoc();
    if (Size == 1 && Parser.getTok().is(AsmToken::String)) {
      std::string Bytes;
      if (parseTIStringLiteral(Bytes))
        return true;
      Out.emitBytes(Bytes);
      return false;
    }

    const MCExpr *Value;
    if (parseDataExpr(Value))
      return true;
    if (const auto *Constant = dyn_cast<MCConstantExpr>(Value)) {
      const int64_t Int = Constant->getValue();
      if (!isUIntN(Size * 8, Int) && !isIntN(Size * 8, Int) &&
          Parser.Warning(ExprLoc, "TI integer value truncated"))
        return true;
      Out.emitIntValue(static_cast<uint64_t>(Int) &
                           maskTrailingOnes<uint64_t>(Size * 8),
                       Size);
    } else {
      Out.emitValue(Value, Size, ExprLoc);
    }
    return false;
  });
}

static unsigned getTIFloatSize(StringRef Name) {
  return StringSwitch<unsigned>(Name)
      .Case(".float", 4)
      .Case(".double", 8)
      .Default(0);
}

bool TMS340AsmParser::parseTIFloat(unsigned Size, StringRef Label, SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  if (Parser.checkForValidSection())
    return true;
  SectionsWithUnalignedData.insert(Out.getCurrentSection());
  if (!Label.empty()) {
    MCSymbol *Sym = getNewTILabel(Label, Loc);
    if (!Sym)
      return true;
    Out.emitLabel(Sym, Loc);
  }

  return Parser.parseMany([&]() {
    const SMLoc OperandLoc = Parser.getTok().getLoc();
    const bool Negative = parseOptionalToken(AsmToken::Minus);
    if (!Negative)
      parseOptionalToken(AsmToken::Plus);
    if (Parser.getTok().isNot(AsmToken::Real) &&
        Parser.getTok().isNot(AsmToken::Integer))
      return Error(OperandLoc, "expected a TI floating-point literal");

    APFloat Value(APFloat::IEEEquad());
    const auto Rounding = APFloat::rmNearestTiesToEven;
    auto Status =
        Value.convertFromString(Parser.getTok().getString(), Rounding);
    if (errorToBool(Status.takeError()))
      return Error(OperandLoc, "invalid TI floating-point literal");
    Parser.Lex();

    if (Value.isZero() && !(*Status & APFloat::opUnderflow)) {
      Out.emitIntValue(0, Size);
      return false;
    }

    // TI represents the mantissa as an explicit binary fraction in [0.5, 1).
    const unsigned FractionBits = Size == 4 ? 23 : 52;
    const int Bias = Size == 4 ? 127 : 1023;
    if (!Value.isFinite() || Value.isZero())
      return Error(OperandLoc, "TI floating-point value is out of range");
    int Exponent;
    APFloat Fraction = frexp(Value, Exponent, Rounding);
    APSInt EncodedFraction(FractionBits + 1, true);
    bool Exact;
    scalbn(Fraction, FractionBits, Rounding)
        .convertToInteger(EncodedFraction, Rounding, &Exact);
    uint64_t Mantissa = EncodedFraction.getZExtValue();
    if (Mantissa == (uint64_t(1) << FractionBits)) {
      Mantissa >>= 1;
      ++Exponent;
    }
    if (Exponent + Bias <= 0 || Exponent + Bias > 2 * Bias)
      return Error(OperandLoc, "TI floating-point value is out of range");
    uint64_t Bits = (uint64_t(Negative) << (Size * 8 - 1)) |
                    (uint64_t(Exponent + Bias) << FractionBits) | Mantissa;
    Out.emitIntValue(Bits, Size);
    return false;
  });
}

bool TMS340AsmParser::parseTIStringLiteral(std::string &Data) {
  MCAsmParser &Parser = getParser();
  if (Parser.getTok().isNot(AsmToken::String))
    return Error(Parser.getTok().getLoc(), "expected a TI string literal");
  Data.clear();
  while (true) {
    const char *End = Parser.getTok().getEndLoc().getPointer();
    Data += Parser.getTok().getStringContents();
    Parser.Lex();
    if (Parser.getTok().isNot(AsmToken::String) ||
        Parser.getTok().getLoc().getPointer() != End)
      return false;
    Data += '"';
  }
}

bool TMS340AsmParser::parseTIString(StringRef Label, SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  if (Parser.checkForValidSection())
    return true;
  SectionsWithUnalignedData.insert(Out.getCurrentSection());
  if (!Label.empty()) {
    MCSymbol *Sym = getNewTILabel(Label, Loc);
    if (!Sym)
      return true;
    Out.emitLabel(Sym, Loc);
  }

  return Parser.parseMany([&]() {
    if (Parser.getTok().is(AsmToken::String)) {
      std::string Bytes;
      if (parseTIStringLiteral(Bytes))
        return true;
      Out.emitBytes(Bytes);
      return false;
    }

    const SMLoc OperandLoc = Parser.getTok().getLoc();
    int64_t Value;
    if (Parser.parseAbsoluteExpression(Value))
      return true;
    if (!isUInt<8>(Value) && !isInt<8>(Value) &&
        Parser.Warning(OperandLoc, "TI string byte value truncated"))
      return true;
    Out.emitInt8(static_cast<uint8_t>(Value));
    return false;
  });
}

TMS340AsmParser::BitTail &TMS340AsmParser::getBitTail(MCStreamer &Out) {
  BitTail &Tail = BitTails[Out.getCurrentSection()];
  if (!Tail.Available)
    return Tail;

  // Section switches can leave empty fragments after the partial byte.
  // Any intervening emission has advanced to at least the next byte.
  MCFragment *End = Out.getCurrentFragment();
  MCFragment *F = Tail.Fragment;
  if (F->getKind() == MCFragment::FT_Data &&
      F->getFixedSize() == Tail.Byte + 1) {
    while (true) {
      if (F == End)
        return Tail;
      F = F->getNext();
      if (!F || F->getKind() != MCFragment::FT_Data || F->getFixedSize())
        break;
    }
  }

  Tail = {};
  return Tail;
}

void TMS340AsmParser::reserveBits(MCStreamer &Out, uint64_t Bits) {
  BitTail &Tail = getBitTail(Out);
  if (Bits <= Tail.Available) {
    Tail.Available -= Bits;
    return;
  }

  Bits -= Tail.Available;
  if (Bits / 8)
    Out.emitZeros(Bits / 8);
  Tail = {};
  if (unsigned Used = Bits % 8) {
    Out.emitInt8(0);
    Tail = {Out.getCurrentFragment(), Out.getCurFragSize() - 1, 8 - Used};
  }
}

void TMS340AsmParser::emitAbsoluteField(MCStreamer &Out, uint32_t Value,
                                        unsigned Width) {
  BitTail &Tail = getBitTail(Out);
  if (Tail.Available) {
    const unsigned Used = std::min(Width, Tail.Available);
    const unsigned LowBits = Value & maskTrailingOnes<uint32_t>(Used);
    Tail.Fragment->getContents()[Tail.Byte] |=
        static_cast<char>(LowBits << (8 - Tail.Available));
    Tail.Available -= Used;
    Value >>= Used;
    Width -= Used;
  }
  if (!Width)
    return;
  Out.emitIntValue(Value, divideCeil(Width, 8));
  const unsigned Available = (8 - Width) & 7;
  Tail = {Out.getCurrentFragment(), Out.getCurFragSize() - 1, Available};
}

void TMS340AsmParser::emitRelocatableField(MCStreamer &Out, const MCExpr *Value,
                                           SMLoc Loc) {
  BitTail &Tail = getBitTail(Out);
  if (!Tail.Available) {
    Out.emitValue(Value, 4, Loc);
    return;
  }

  // The field may begin in a fragment emitted before a section switch.
  // Patch the first byte and the following four bytes independently.
  Out.visitUsedExpr(*Value);
  const unsigned Shift = 8 - Tail.Available;
  Tail.Fragment->addFixup(MCFixup::create(
      Tail.Byte, Value, TMS340::fixup_tms340_field32_start + Shift));
  Out.getCurrentFragment()->addFixup(MCFixup::create(
      Out.getCurFragSize(), Value, TMS340::fixup_tms340_field32_cont + Shift));
  Out.emitInt32(0);
  Tail = {Out.getCurrentFragment(), Out.getCurFragSize() - 1, Tail.Available};
}

void TMS340AsmParser::prepareTIInstruction() {
  MCStreamer &Out = getParser().getStreamer();
  if (SectionsWithUnalignedData.erase(Out.getCurrentSection()))
    Out.emitValueToAlignment(Align(2));
}

bool TMS340AsmParser::parseTIAlignment(bool Cache, StringRef Label, SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  if (Parser.checkForValidSection() || Parser.parseEOL())
    return true;

  SectionsWithUnalignedData.erase(Out.getCurrentSection());
  if (Out.hasRawTextSupport()) {
    Out.emitRawText(Cache ? "\t.align" : "\t.even");
  } else {
    Out.emitValueToAlignment(Align(2));
    if (Cache) {
      const Align Boundary(getSTI().hasFeature(TMS340::FeatureTMS34020) ? 128
                                                                        : 64);
      MCSection *Sec = Out.getCurrentSectionOnly();
      if (Sec->isBssSection())
        Out.emitValueToAlignment(Boundary);
      else
        Out.emitCodeAlignment(Boundary, getSTI());
      if (MCAssembler *Asm = Out.getAssemblerPtr())
        setTMS340COFFCacheAlignment(Asm->getWriter(), *Sec);
    }
  }
  if (!Label.empty()) {
    MCSymbol *Sym = getNewTILabel(Label, Loc);
    if (!Sym)
      return true;
    Out.emitLabel(Sym, Loc);
  }
  return false;
}

bool TMS340AsmParser::parseField(StringRef Label, SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  const SMLoc ValueLoc = Parser.getTok().getLoc();
  const MCExpr *Value;
  int64_t Width = 32;
  SectionsWithUnalignedData.insert(Out.getCurrentSection());
  if (Parser.checkForValidSection() || parseDataExpr(Value))
    return true;
  if (parseOptionalToken(AsmToken::Comma)) {
    const SMLoc WidthLoc = Parser.getTok().getLoc();
    if (Parser.parseAbsoluteExpression(Width))
      return true;
    if (Width < 1 || Width > 32)
      return Error(WidthLoc, "TI field size must be between 1 and 32 bits");
  }
  if (Parser.parseEOL())
    return true;

  if (!Label.empty()) {
    MCSymbol *Sym = getNewTILabel(Label, Loc);
    if (!Sym)
      return true;
    Out.emitLabel(Sym, Loc);
    onLabelParsed(Sym);
  }

  MCAssembler *Asm = Out.getAssemblerPtr();
  int64_t Int;
  const bool Absolute = Value->evaluateAsAbsolute(Int, Asm);
  if (!Absolute && Width != 32)
    return Error(ValueLoc, "relocatable TI fields require a width of 32 bits");
  if (Absolute && !isUIntN(Width, Int) && !isIntN(Width, Int))
    return Error(ValueLoc,
                 "TI field value does not fit in the specified width");

  if (!Asm) {
    if (Out.hasRawTextSupport()) {
      std::string Text;
      raw_string_ostream OS(Text);
      OS << "\t.field ";
      Out.getContext().getAsmInfo().printExpr(OS, *Value);
      OS << ", " << Width;
      Out.emitRawText(Text);
    }
    return false;
  }

  if (Absolute)
    emitAbsoluteField(
        Out, static_cast<uint32_t>(Int) & maskTrailingOnes<uint32_t>(Width),
        Width);
  else
    emitRelocatableField(Out, Value, ValueLoc);
  return false;
}

void TMS340AsmParser::onLabelParsed(MCSymbol *Sym) {
  if (!getSTI().hasFeature(TMS340::FeatureTICOFF))
    return;
  MCStreamer &Out = getParser().getStreamer();
  if (MCAssembler *Asm = Out.getAssemblerPtr())
    if (unsigned Available = getBitTail(Out).Available)
      setTMS340COFFSymbolBitOffset(Asm->getWriter(), *Sym,
                                   -static_cast<int8_t>(Available));
}

bool TMS340AsmParser::parseBitReservation(bool LabelAtEnd, StringRef Label,
                                          SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  const SMLoc SizeLoc = Parser.getTok().getLoc();
  int64_t Bits;
  if (Parser.checkForValidSection() || Parser.parseAbsoluteExpression(Bits) ||
      Parser.parseEOL())
    return true;
  if (Bits < 0 || Bits > UINT32_MAX - 15)
    return Error(SizeLoc, "invalid TI reservation size in bits");

  MCSymbol *Sym = nullptr;
  if (!Label.empty()) {
    Sym = getNewTILabel(Label, Loc);
    if (!Sym)
      return true;
  }

  if (!Out.getAssemblerPtr()) {
    if (Sym)
      Out.MCStreamer::emitLabel(Sym, Loc);
    if (Out.hasRawTextSupport())
      Out.emitRawText(Twine(Label) + (Sym ? ":" : "") +
                      (LabelAtEnd ? "\t.bes " : "\t.space ") + Twine(Bits));
    return false;
  }

  SectionsWithUnalignedData.insert(Out.getCurrentSection());

  // GSPA places a .bes label at the position immediately after the range.
  if (Sym && !LabelAtEnd) {
    Out.emitLabel(Sym, Loc);
    onLabelParsed(Sym);
  }
  reserveBits(Out, Bits);
  if (Sym && LabelAtEnd) {
    Out.emitLabel(Sym, Loc);
    onLabelParsed(Sym);
  }
  return false;
}

bool TMS340AsmParser::reserveStorage(MCSection &Section, StringRef Name,
                                     SMLoc Loc, uint64_t Bits,
                                     Align Alignment) {
  MCStreamer &Out = getParser().getStreamer();
  MCSymbol *Sym = getNewTILabel(Name, Loc);
  if (!Sym)
    return true;
  Out.pushSection();
  Out.switchSection(&Section);
  if (Alignment > Align(1))
    Out.emitValueToAlignment(Alignment);
  Out.emitLabel(Sym, Loc);
  onLabelParsed(Sym);
  if (Out.getAssemblerPtr())
    reserveBits(Out, Bits);
  Out.popSection();
  return false;
}

bool TMS340AsmParser::parseBSS() {
  MCAsmParser &Parser = getParser();
  const SMLoc Loc = Parser.getTok().getLoc();
  StringRef Name;
  if (Parser.parseIdentifier(Name))
    return Error(Loc, "expected a symbol name");
  if (Parser.parseComma())
    return true;
  return parseStorageSize(
      Name, Loc, *Parser.getContext().getObjectFileInfo()->getBSSSection());
}

bool TMS340AsmParser::parseStorageSize(StringRef Name, SMLoc Loc,
                                       MCSection &Section) {
  MCAsmParser &Parser = getParser();
  int64_t Bits, WordAlignment = 0;
  if (Parser.parseAbsoluteExpression(Bits))
    return true;
  if (Bits < 0 || Bits > UINT32_MAX - 15)
    return Error(Loc, "invalid TI reservation size in bits");
  if (parseOptionalToken(AsmToken::Comma) &&
      Parser.parseAbsoluteExpression(WordAlignment))
    return true;
  if (Parser.parseEOL())
    return true;

  MCStreamer &Out = Parser.getStreamer();
  if (Out.hasRawTextSupport()) {
    if (Section.getName() == ".bss")
      Out.emitRawText(Twine("\t.bss ") + Name + ", " + Twine(Bits) + ", " +
                      Twine(WordAlignment));
    else
      Out.emitRawText(Twine(Name) + ":\t.usect \"" + Section.getName() +
                      "\", " + Twine(Bits) + ", " + Twine(WordAlignment));
    return false;
  }
  // TI GSPCL 5.01 requests 32-bit alignment for C integers. Keep the
  // legacy word-alignment flag for existing assembly sources.
  Align Alignment(WordAlignment == 32 ? 4 : WordAlignment ? 2 : 1);
  return reserveStorage(Section, Name, Loc, Bits, Alignment);
}

MCSectionELF *TMS340AsmParser::getTISection(StringRef Name, unsigned Type,
                                            SMLoc Loc) {
  if (Name.empty() || Name.size() > 8 || Name.contains('\0')) {
    Error(Loc, "TI COFF section name must contain 1 to 8 bytes");
    return nullptr;
  }

  auto *Sec = getParser().getContext().getELFSection(
      Name, Type, ELF::SHF_ALLOC | ELF::SHF_WRITE);
  if (Sec->getType() != Type) {
    Error(Loc, Twine("conflicting TI section type for '") + Name + "'");
    return nullptr;
  }
  return Sec;
}

bool TMS340AsmParser::parseSection() {
  MCAsmParser &Parser = getParser();
  const SMLoc Loc = Parser.getTok().getLoc();
  std::string Name;
  if (parseTIStringLiteral(Name) || Parser.parseEOL())
    return true;
  auto *Section = getTISection(Name, ELF::SHT_PROGBITS, Loc);
  if (!Section)
    return true;
  Parser.getStreamer().switchSection(Section);
  return false;
}

bool TMS340AsmParser::parseUsect(StringRef Name, SMLoc Loc) {
  MCAsmParser &Parser = getParser();
  const SMLoc SectionLoc = Parser.getTok().getLoc();
  std::string SectionName;
  if (parseTIStringLiteral(SectionName) || Parser.parseComma())
    return true;
  auto *Section = getTISection(SectionName, ELF::SHT_NOBITS, SectionLoc);
  if (!Section)
    return true;
  return parseStorageSize(Name, Loc, *Section);
}

bool TMS340AsmParser::parsePrimaryExpr(const MCExpr *&Res, SMLoc &EndLoc) {
  MCAsmParser &Parser = getParser();
  if (!getSTI().hasFeature(TMS340::FeatureTICOFF) ||
      Parser.getTok().isNot(AsmToken::Dollar))
    return MCTargetAsmParser::parsePrimaryExpr(Res, EndLoc);

  if (Parser.checkForValidSection())
    return true;
  EndLoc = Parser.getTok().getEndLoc();
  Parser.Lex();
  MCSymbol *PC = Parser.getContext().createTempSymbol();
  Parser.getStreamer().emitLabel(PC);
  onLabelParsed(PC);
  Res = MCSymbolRefExpr::create(PC, Parser.getContext());
  return false;
}

bool TMS340AsmParser::parseEquate(StringRef Name) {
  MCAsmParser &Parser = getParser();
  MCSymbol *Sym = nullptr;
  const MCExpr *Value;
  if (MCParserUtils::parseAssignmentExpression(Name, false, Parser, Sym, Value))
    return true;
  if (Sym)
    Parser.getStreamer().emitAssignment(Sym, Value);
  return false;
}

ParseStatus TMS340AsmParser::parseLabeledDirective(StringRef Label, SMLoc Loc) {
  if (!getSTI().hasFeature(TMS340::FeatureTICOFF))
    return ParseStatus::NoMatch;
  MCAsmParser &Parser = getParser();
  const bool HasColon = Parser.getTok().is(AsmToken::Colon);
  if (!HasColon && Label.starts_with("."))
    return ParseStatus::NoMatch;
  const AsmToken Op = HasColon ? Parser.getLexer().peekTok() : Parser.getTok();
  if (!Op.is(AsmToken::Identifier))
    return ParseStatus::NoMatch;
  StringRef Name = Op.getIdentifier();
  if (HasColon && !Name.starts_with(".")) {
    prepareTIInstruction();
    return ParseStatus::NoMatch;
  }
  const bool IsUsect = Name.equals_insensitive(".usect");
  const unsigned IntegerSize = getTIIntegerSize(Name.lower());
  const bool IsString = Name.equals_insensitive(".string");
  const unsigned FloatSize = getTIFloatSize(Name.lower());
  const bool IsBes = Name.equals_insensitive(".bes");
  const bool IsReservation = IsBes || Name.equals_insensitive(".space");
  const bool IsField = Name.equals_insensitive(".field");
  const bool IsCacheAlign = Name.equals_insensitive(".align");
  const bool IsAlignment = IsCacheAlign || Name.equals_insensitive(".even");
  if (!IsUsect && !IntegerSize && !IsString && !FloatSize && !IsReservation &&
      !IsField && !IsAlignment && !Name.equals_insensitive(".set"))
    return ParseStatus::NoMatch;
  if (HasColon)
    Parser.Lex();
  Parser.Lex();
  if (IntegerSize)
    return parseTIIntegerData(IntegerSize, Label, Loc);
  if (IsString)
    return parseTIString(Label, Loc);
  if (FloatSize)
    return parseTIFloat(FloatSize, Label, Loc);
  if (IsReservation)
    return parseBitReservation(IsBes, Label, Loc);
  if (IsField)
    return parseField(Label, Loc);
  if (IsAlignment)
    return parseTIAlignment(IsCacheAlign, Label, Loc);
  return IsUsect ? parseUsect(Label, Loc) : parseEquate(Label);
}

bool TMS340AsmParser::parseExternal(ExternalKind Kind) {
  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  do {
    const SMLoc Loc = Parser.getTok().getLoc();
    StringRef Name;
    if (Parser.parseIdentifier(Name))
      return Error(Loc, "expected an external symbol name");
    MCSymbol *Sym = Out.getContext().getOrCreateSymbol(Name);
    auto [It, Inserted] =
        ExternalDeclarations.try_emplace(Sym, ExternalDecl{Kind, Loc});
    if (!Inserted && Kind != ExternalKind::Global) {
      if (It->second.Kind != ExternalKind::Global && It->second.Kind != Kind)
        return Error(Loc, "symbol declared with both .def and .ref");
      It->second = {Kind, Loc};
    }
    if (!Out.emitSymbolAttribute(Sym, MCSA_Global))
      return Error(Loc, "invalid external symbol");
  } while (parseOptionalToken(AsmToken::Comma));
  return Parser.parseEOL();
}

const MCExpr *TMS340AsmParser::getDebugLocation(SMLoc Loc) {
  MCStreamer &Out = getParser().getStreamer();
  MCSymbol *Sym = Out.getContext().createTempSymbol();
  Out.emitLabel(Sym, Loc);
  onLabelParsed(Sym);
  return MCSymbolRefExpr::create(Sym, Out.getContext(), Loc);
}

bool TMS340AsmParser::parseDebugNumber(uint16_t &Value, uint16_t Max) {
  MCAsmParser &Parser = getParser();
  const SMLoc Loc = Parser.getTok().getLoc();
  int64_t Number;
  if (Parser.parseAbsoluteExpression(Number))
    return true;
  if (Number < 0 || Number > Max)
    return Error(Loc, "TI debug operand is out of range");
  Value = Number;
  return false;
}

bool TMS340AsmParser::parseDebugSymbol(TMS340::COFFDebugRecord &Record) {
  using namespace TMS340;
  MCAsmParser &Parser = getParser();
  if (Parser.parseIdentifier(Record.Name))
    return Error(Parser.getTok().getLoc(), "expected a TI debug symbol name");
  if (Parser.parseComma() || Parser.parseExpression(Record.Value))
    return true;

  auto ParseOptional = [&](uint16_t &Value, uint16_t Max = UINT16_MAX) {
    return parseOptionalToken(AsmToken::Comma) &&
           Parser.getTok().isNot(AsmToken::Comma) &&
           Parser.getTok().isNot(AsmToken::EndOfStatement) &&
           parseDebugNumber(Value, Max);
  };
  uint16_t Storage = 0;
  if (ParseOptional(Record.Type) || ParseOptional(Storage, UINT8_MAX) ||
      ParseOptional(Record.Size))
    return true;
  Record.Storage = Storage;
  if (parseOptionalToken(AsmToken::Comma) &&
      Parser.getTok().isNot(AsmToken::Comma) &&
      Parser.getTok().isNot(AsmToken::EndOfStatement) &&
      Parser.parseIdentifier(Record.TagName))
    return Error(Parser.getTok().getLoc(), "expected a TI debug tag name");
  while (parseOptionalToken(AsmToken::Comma)) {
    if (Record.Dimensions.size() == 4)
      return Error(Record.Loc,
                   "TI debug records support up to four dimensions");
    uint16_t Dimension = 0;
    if (Parser.getTok().isNot(AsmToken::Comma) &&
        Parser.getTok().isNot(AsmToken::EndOfStatement) &&
        parseDebugNumber(Dimension))
      return true;
    Record.Dimensions.push_back(Dimension);
  }

  if (Parser.parseEOL())
    return true;
  if (Record.RecordKind == COFFDebugRecord::Member)
    return false;

  MCStreamer &Out = Parser.getStreamer();
  Out.visitUsedExpr(*Record.Value);
  if (Record.Storage == C_EXT)
    if (const auto *Ref = dyn_cast<MCSymbolRefExpr>(Record.Value))
      if (Ref->getSymbol().getName() == Record.Name)
        Out.emitSymbolAttribute(&const_cast<MCSymbol &>(Ref->getSymbol()),
                                MCSA_Global);
  if (isCOFFFunction(Record.Type))
    PendingFunction = DebugRecords.size();
  return false;
}

bool TMS340AsmParser::parseDebugScope(TMS340::COFFDebugRecord &Record) {
  using namespace TMS340;
  using Kind = COFFDebugRecord::Kind;
  MCAsmParser &Parser = getParser();
  if (Parser.getTok().isNot(AsmToken::EndOfStatement) &&
      parseDebugNumber(Record.LineNumber))
    return true;
  if (Record.RecordKind == Kind::FunctionEnd) {
    auto ParseFrameField = [&](uint32_t &Field) {
      int64_t Value;
      if (Parser.parseAbsoluteExpression(Value))
        return true;
      if (!isUInt<32>(Value))
        return Error(Record.Loc, "TI debug frame field must fit in 32 bits");
      Field = Value;
      return false;
    };
    if (parseOptionalToken(AsmToken::Comma)) {
      if (ParseFrameField(Record.RegisterMask) ||
          (parseOptionalToken(AsmToken::Comma) &&
           ParseFrameField(Record.FrameSize)))
        return true;
    }
  }
  if (Parser.checkForValidSection() || Parser.parseEOL())
    return true;
  Record.Value = getDebugLocation(Record.Loc);
  switch (Record.RecordKind) {
  case Kind::FunctionBegin:
    if (DebugFunction)
      return Error(Record.Loc, "nested TI debug functions are unsupported");
    if (!PendingFunction)
      return Error(Record.Loc, ".func requires a preceding function .sym");
    Record.Related = *PendingFunction;
    PendingFunction.reset();
    DebugFunction = DebugRecords.size();
    return false;
  case Kind::FunctionEnd:
    if (!DebugFunction)
      return Error(Record.Loc, ".endfunc without .func");
    if (!DebugBlocks.empty())
      return Error(Record.Loc, ".endfunc before closing a TI debug block");
    Record.Related = *DebugFunction;
    DebugFunction.reset();
    return false;
  case Kind::BlockBegin:
    if (!DebugFunction)
      return Error(Record.Loc, ".block outside a TI debug function");
    DebugBlocks.push_back(DebugRecords.size());
    return false;
  case Kind::BlockEnd:
    if (DebugBlocks.empty())
      return Error(Record.Loc, ".endblock without .block");
    Record.Related = DebugBlocks.pop_back_val();
    return false;
  default:
    llvm_unreachable("expected a TI debug scope directive");
  }
}

ParseStatus TMS340AsmParser::parseDebugDirective(AsmToken Directive) {
  using namespace TMS340;
  using Kind = COFFDebugRecord::Kind;
  StringRef Name = Directive.getIdentifier();
  auto RecordKind = StringSwitch<std::optional<Kind>>(Name.lower())
                        .Case(".sym", Kind::Symbol)
                        .Case(".func", Kind::FunctionBegin)
                        .Case(".endfunc", Kind::FunctionEnd)
                        .Case(".line", Kind::Line)
                        .Case(".block", Kind::BlockBegin)
                        .Case(".endblock", Kind::BlockEnd)
                        .Case(".stag", Kind::Tag)
                        .Case(".utag", Kind::Tag)
                        .Case(".etag", Kind::Tag)
                        .Case(".member", Kind::Member)
                        .Case(".eos", Kind::EndTag)
                        .Default(std::nullopt);
  if (!RecordKind)
    return ParseStatus::NoMatch;

  MCAsmParser &Parser = getParser();
  MCStreamer &Out = Parser.getStreamer();
  if (Out.hasRawTextSupport()) {
    StringRef Operands = Parser.parseStringToEndOfStatement();
    Out.emitRawText(Twine("\t") + Name + " " + Operands);
    return Parser.parseEOL();
  }

  COFFDebugRecord Record{*RecordKind, Directive.getLoc(), {}};
  if (DebugTag && *RecordKind != Kind::Member && *RecordKind != Kind::EndTag)
    return Error(Record.Loc, "TI debug tag must end with .eos");

  switch (*RecordKind) {
  case Kind::Symbol:
  case Kind::Member:
    if (*RecordKind == Kind::Member && !DebugTag)
      return Error(Record.Loc, ".member outside a TI debug tag");
    if (parseDebugSymbol(Record))
      return ParseStatus::Failure;
    break;
  case Kind::FunctionBegin:
  case Kind::FunctionEnd:
  case Kind::BlockBegin:
  case Kind::BlockEnd:
    if (parseDebugScope(Record))
      return ParseStatus::Failure;
    break;
  case Kind::Line:
    if (!DebugFunction)
      return Error(Record.Loc, ".line outside a TI debug function");
    if (parseDebugNumber(Record.LineNumber))
      return ParseStatus::Failure;
    if (!Record.LineNumber)
      return Error(Record.Loc, "TI .line number must be positive");
    if (parseOptionalToken(AsmToken::Comma)) {
      if (Parser.parseExpression(Record.Value))
        return ParseStatus::Failure;
      Out.visitUsedExpr(*Record.Value);
    }
    if (Parser.parseEOL())
      return ParseStatus::Failure;
    if (!Record.Value)
      Record.Value = getDebugLocation(Record.Loc);
    Record.Related = *DebugFunction;
    break;
  case Kind::Tag:
    if (Parser.parseIdentifier(Record.Name))
      return Error(Parser.getTok().getLoc(), "expected a TI debug tag name");
    if ((parseOptionalToken(AsmToken::Comma) &&
         parseDebugNumber(Record.Size)) ||
        Parser.parseEOL())
      return ParseStatus::Failure;
    Record.Type = Name.equals_insensitive(".stag")   ? T_STRUCT
                  : Name.equals_insensitive(".utag") ? T_UNION
                                                     : T_ENUM;
    Record.Storage = Record.Type == T_STRUCT  ? C_STRTAG
                     : Record.Type == T_UNION ? C_UNTAG
                                              : C_ENTAG;
    DebugTag = DebugRecords.size();
    break;
  case Kind::EndTag:
    if (!DebugTag)
      return Error(Record.Loc, ".eos without a TI debug tag");
    if (Parser.parseEOL())
      return ParseStatus::Failure;
    Record.Related = *DebugTag;
    DebugTag.reset();
    break;
  }
  DebugRecords.push_back(std::move(Record));
  return ParseStatus::Success;
}

void TMS340AsmParser::onEndOfFile() {
  if (DebugFunction)
    Error(DebugRecords[*DebugFunction].Loc, "unterminated TI debug function");
  if (DebugTag)
    Error(DebugRecords[*DebugTag].Loc, "unterminated TI debug tag");
  MCAssembler *Asm = getParser().getStreamer().getAssemblerPtr();
  if (Asm && !DebugRecords.empty())
    TMS340::appendCOFFDebugRecords(Asm->getWriter(), DebugRecords);
  for (const auto &[Sym, Decl] : ExternalDeclarations) {
    if (Decl.Kind == ExternalKind::Def && Sym->isUndefined())
      Error(Decl.Loc,
            Twine("symbol declared with .def is undefined: ") + Sym->getName());
    if (Decl.Kind == ExternalKind::Ref && !Sym->isUndefined())
      Error(Decl.Loc,
            Twine("symbol declared with .ref is defined: ") + Sym->getName());
    if (Decl.Kind == ExternalKind::Global && Asm && Sym->isUndefined())
      setTMS340COFFOptionalImport(Asm->getWriter(), *Sym);
  }
}

ParseStatus TMS340AsmParser::parseDirective(AsmToken DirectiveID) {
  if (getSTI().hasFeature(TMS340::FeatureTICOFF)) {
    ParseStatus Debug = parseDebugDirective(DirectiveID);
    if (!Debug.isNoMatch())
      return Debug;
    StringRef Name = DirectiveID.getIdentifier();
    if (Name.equals_insensitive(".file") &&
        getParser().getTok().is(AsmToken::String)) {
      std::string Filename;
      if (parseTIStringLiteral(Filename) || getParser().parseEOL())
        return ParseStatus::Failure;
      getParser().getStreamer().emitFileDirective(Filename);
      return ParseStatus::Success;
    }
    if (Name.equals_insensitive(".global"))
      return parseExternal(ExternalKind::Global);
    if (Name.equals_insensitive(".def"))
      return parseExternal(ExternalKind::Def);
    if (Name.equals_insensitive(".ref"))
      return parseExternal(ExternalKind::Ref);
    if (unsigned Size = getTIIntegerSize(Name.lower()))
      return parseTIIntegerData(Size);
    if (Name.equals_insensitive(".string"))
      return parseTIString();
    if (unsigned Size = getTIFloatSize(Name.lower()))
      return parseTIFloat(Size);
    if (Name.equals_insensitive(".space") || Name.equals_insensitive(".bes"))
      return parseBitReservation(Name.equals_insensitive(".bes"));
    if (Name.equals_insensitive(".field"))
      return parseField();
    if (Name.equals_insensitive(".align") || Name.equals_insensitive(".even"))
      return parseTIAlignment(Name.equals_insensitive(".align"));
  }
  if (getSTI().hasFeature(TMS340::FeatureTICOFF) &&
      DirectiveID.getIdentifier().equals_insensitive(".sect"))
    return parseSection();
  if (getSTI().hasFeature(TMS340::FeatureTICOFF) &&
      DirectiveID.getIdentifier().equals_insensitive(".bss")) {
    if (getParser().getTok().is(AsmToken::EndOfStatement))
      return ParseStatus::NoMatch;
    return parseBSS();
  }
  if (!DirectiveID.getIdentifier().equals_insensitive(".coproc"))
    return ParseStatus::NoMatch;
  if (!getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(DirectiveID.getLoc(), "directive requires: TMS34020");

  CoprocessorOperand ID;
  if (parseCoprocessorImmediate("coprocessor ID", 3, ID) ||
      getParser().parseEOL())
    return ParseStatus::Failure;
  DefaultCoprocessorID = ID.Value;
  return ParseStatus::Success;
}

bool TMS340AsmParser::parseImmediateWidth(StringRef Name, SMLoc ImmLoc,
                                          int64_t &Imm, unsigned LongOpcode,
                                          unsigned &Opcode, bool Relocatable) {
  if (!parseOptionalToken(AsmToken::Comma)) {
    if (Relocatable || !isInt<16>(Imm))
      Opcode = LongOpcode;
    return false;
  }

  MCAsmParser &Parser = getParser();
  const AsmToken &Token = Parser.getTok();
  StringRef Width =
      Token.is(AsmToken::Identifier) ? Token.getIdentifier() : StringRef();
  if (Width.equals_insensitive("W")) {
    if (Relocatable)
      return Error(ImmLoc, "symbolic immediate requires L");
    if (!isInt<16>(Imm) &&
        Warning(ImmLoc,
                Twine(Name.upper()) + " immediate truncated to 16 bits"))
      return true;
    Imm = SignExtend64<16>(Imm);
  } else if (Width.equals_insensitive("L")) {
    Opcode = LongOpcode;
    // The explicit L selector sign-extends a 16-bit immediate pattern.
    if (isUInt<16>(Imm))
      Imm = SignExtend64<16>(Imm);
  } else {
    return Error(Token.getLoc(), Twine("expected W or L after ") +
                                     Name.upper() + " destination");
  }

  Parser.Lex();
  return false;
}

bool TMS340AsmParser::parseInstruction(ParseInstructionInfo &, StringRef Name,
                                       SMLoc NameLoc, OperandVector &Operands) {
  if (getSTI().hasFeature(TMS340::FeatureTICOFF))
    prepareTIInstruction();
  if (Name.equals_insensitive("MOVB") || Name.equals_insensitive("MOVE"))
    return parseMove(Name, NameLoc, Operands);
  if (Name.equals_insensitive("SWAPF"))
    return parseSwapField(Name, NameLoc, Operands);
  if (Name.equals_insensitive("CEXEC"))
    return parseCoprocessorExec(Name, NameLoc, Operands);
  if (Name.equals_insensitive("MOVF") || Name.equals_insensitive("MOVD"))
    return parseFPUMove(Name, NameLoc, Operands);
  const auto FPUOp = StringSwitch<std::optional<FPUArithmetic>>(Name)
                         .CasesLower({"ADDF", "ADDD"}, FPUArithmetic::Add)
                         .CasesLower({"SUBF", "SUBD"}, FPUArithmetic::Subtract)
                         .CasesLower({"CMPF", "CMPD"}, FPUArithmetic::Compare)
                         .CasesLower({"MPYF", "MPYD"}, FPUArithmetic::Multiply)
                         .CasesLower({"DIVF", "DIVD"}, FPUArithmetic::Divide)
                         .Default(std::nullopt);
  if (FPUOp)
    return parseFPUArithmetic(Name, NameLoc, Operands, *FPUOp);
  const auto Conversion =
      StringSwitch<std::optional<FPUConversion>>(Name)
          .CaseLower("CVFD",
                     FPUConversion{FPUConversionMode::BetweenFloats, false})
          .CaseLower("CVDF",
                     FPUConversion{FPUConversionMode::BetweenFloats, true})
          .CaseLower("CVFI", FPUConversion{FPUConversionMode::ToInteger, false})
          .CaseLower("CVDI", FPUConversion{FPUConversionMode::ToInteger, true})
          .CaseLower("CVIF",
                     FPUConversion{FPUConversionMode::FromInteger, false})
          .CaseLower("CVID",
                     FPUConversion{FPUConversionMode::FromInteger, true})
          .Default(std::nullopt);
  if (Conversion)
    return parseFPUConversion(Name, NameLoc, Operands, *Conversion);
  if (Name.equals_insensitive("CMOVCS") || Name.equals_insensitive("GETCST"))
    return parseCoprocessorStatus(Name, NameLoc, Operands);
  if (Name.equals_insensitive("CMOVGC"))
    return parseCoprocessorWrite(Name, NameLoc, Operands);
  if (Name.equals_insensitive("CMOVCG"))
    return parseCoprocessorRead(Name, NameLoc, Operands);
  if (Name.equals_insensitive("CMOVCM") || Name.equals_insensitive("CMOVMC"))
    return parseCoprocessorMemory(Name, NameLoc, Operands);
  if (Name.equals_insensitive("PIXT"))
    return parsePixelTransfer(Name, NameLoc, Operands);
  if (Name.equals_insensitive("FILL"))
    return parseFill(Name, NameLoc, Operands);
  if (Name.equals_insensitive("PFILL") || Name.equals_insensitive("TFILL"))
    return parseXYFill(Name, NameLoc, Operands);
  if (Name.equals_insensitive("PIXBLT"))
    return parsePixelBlockTransfer(Name, NameLoc, Operands);
  if (Name.equals_insensitive("BLMOVE"))
    return parseBlockMove(Name, NameLoc, Operands);
  if (Name.equals_insensitive("VBLT") || Name.equals_insensitive("VFILL"))
    return parseVRAMWrite(Name, NameLoc, Operands);
  if (Name.equals_insensitive("LINE") || Name.equals_insensitive("FLINE"))
    return parseDrawLine(Name, NameLoc, Operands);
  if (Name.equals_insensitive("JUMP"))
    return parseControlRegister(Name, NameLoc, TMS340::JUMP, Operands);
  if (Name.equals_insensitive("CALL"))
    return parseControlRegister(Name, NameLoc, TMS340::CALL, Operands);
  if (Name.equals_insensitive("CALLA"))
    return parseAbsoluteControl(Name, NameLoc, TMS340::CALLA, Operands);
  if (Name.equals_insensitive("CALLR"))
    return parseRelativeCall(Name, NameLoc, Operands);
  if (Name.equals_insensitive("RETS"))
    return parseSubroutineReturn(Name, NameLoc, Operands);
  if (Name.equals_insensitive("TRAP") || Name.equals_insensitive("TRAPL"))
    return parseTrap(Name, NameLoc, Operands);
  if (Name.equals_insensitive("EMU"))
    return parseEmulation(Name, NameLoc, Operands);
  if (Name.equals_insensitive("MMTM"))
    return parseRegisterTransfer(Name, NameLoc, TMS340::MMTM, Operands);
  if (Name.equals_insensitive("MMFM"))
    return parseRegisterTransfer(Name, NameLoc, TMS340::MMFM, Operands);
  if (Name.starts_with_insensitive("JA"))
    return parseAbsoluteJump(Name, NameLoc, Operands);
  if (Name.starts_with_insensitive("JR"))
    return parseRelativeJump(Name, NameLoc, Operands);
  const unsigned LoopOpcode = StringSwitch<unsigned>(Name)
                                  .CaseLower("DSJ", TMS340::DSJ)
                                  .CaseLower("DSJEQ", TMS340::DSJEQ)
                                  .CaseLower("DSJNE", TMS340::DSJNE)
                                  .CaseLower("DSJS", TMS340::DSJS)
                                  .Default(0);
  if (LoopOpcode)
    return parseLoopJump(Name, NameLoc, LoopOpcode, Operands);
  const unsigned SystemRegisterOpcode = StringSwitch<unsigned>(Name)
                                            .CaseLower("GETST", TMS340::GETST)
                                            .CaseLower("PUTST", TMS340::PUTST)
                                            .CaseLower("GETPC", TMS340::GETPC)
                                            .CaseLower("EXGPC", TMS340::EXGPC)
                                            .CaseLower("REV", TMS340::REV)
                                            .CaseLower("CVDXYL", TMS340::CVDXYL)
                                            .CaseLower("CVMXYL", TMS340::CVMXYL)
                                            .CaseLower("GETPS", TMS340::GETPS)
                                            .CaseLower("EXGPS", TMS340::EXGPS)
                                            .CaseLower("RPIX", TMS340::RPIX)
                                            .Default(0);
  if (SystemRegisterOpcode) {
    const bool RequiresTMS34020 = SystemRegisterOpcode == TMS340::CVDXYL ||
                                  SystemRegisterOpcode == TMS340::CVMXYL ||
                                  SystemRegisterOpcode == TMS340::GETPS ||
                                  SystemRegisterOpcode == TMS340::EXGPS ||
                                  SystemRegisterOpcode == TMS340::RPIX;
    if (RequiresTMS34020 && !getSTI().hasFeature(TMS340::FeatureTMS34020))
      return Error(NameLoc, "instruction requires: TMS34020");
    return parseControlRegister(Name, NameLoc, SystemRegisterOpcode, Operands);
  }

  const unsigned NoOperandOpcode = StringSwitch<unsigned>(Name)
                                       .CaseLower("NOP", TMS340::NOP)
                                       .CaseLower("PUSHST", TMS340::PUSHST)
                                       .CaseLower("POPST", TMS340::POPST)
                                       .CaseLower("DINT", TMS340::DINT)
                                       .CaseLower("EINT", TMS340::EINT)
                                       .CaseLower("CLRC", TMS340::CLRC)
                                       .CaseLower("SETC", TMS340::SETC)
                                       .CaseLower("RETI", TMS340::RETI)
                                       .CaseLower("RETM", TMS340::RETM)
                                       .CaseLower("IDLE", TMS340::IDLE)
                                       .CaseLower("CLIP", TMS340::CLIP)
                                       .CaseLower("SETCDP", TMS340::SETCDP)
                                       .CaseLower("SETCSP", TMS340::SETCSP)
                                       .CaseLower("SETCMP", TMS340::SETCMP)
                                       .CaseLower("FPIXEQ", TMS340::FPIXEQ)
                                       .CaseLower("FPIXNE", TMS340::FPIXNE)
                                       .CaseLower("LINIT", TMS340::LINIT)
                                       .CaseLower("VLCOL", TMS340::VLCOL)
                                       .CaseLower("MWAIT", TMS340::MWAIT)
                                       .Default(0);
  if (NoOperandOpcode) {
    const bool RequiresTMS34020 =
        NoOperandOpcode == TMS340::RETM || NoOperandOpcode == TMS340::IDLE ||
        NoOperandOpcode == TMS340::CLIP || NoOperandOpcode == TMS340::SETCDP ||
        NoOperandOpcode == TMS340::SETCSP ||
        NoOperandOpcode == TMS340::SETCMP ||
        NoOperandOpcode == TMS340::FPIXEQ ||
        NoOperandOpcode == TMS340::FPIXNE || NoOperandOpcode == TMS340::LINIT ||
        NoOperandOpcode == TMS340::VLCOL || NoOperandOpcode == TMS340::MWAIT;
    if (RequiresTMS34020 && !getSTI().hasFeature(TMS340::FeatureTMS34020))
      return Error(NameLoc, "instruction requires: TMS34020");
    if (getParser().parseEOL())
      return true;
    Operands.push_back(
        std::make_unique<TMS340Operand>(Name, NameLoc, NoOperandOpcode));
    return false;
  }
  if (Name.equals_insensitive("SETF"))
    return parseSetField(Name, NameLoc, Operands);
  const unsigned FieldOpcode = StringSwitch<unsigned>(Name)
                                   .CaseLower("EXGF", TMS340::EXGF)
                                   .CaseLower("SEXT", TMS340::SEXT)
                                   .CaseLower("ZEXT", TMS340::ZEXT)
                                   .Default(0);
  if (FieldOpcode)
    return parseFieldRegister(Name, NameLoc, FieldOpcode, Operands);

  enum class SourceKind {
    Register,
    RegisterOrShiftCount,
    RegisterOrBitIndex,
    CompactImm,
    ExtendedImm,
    LongImm,
    InvertedLongImm,
    ImplicitOne,
    ImplicitDestination,
    None
  };
  struct Opcodes {
    unsigned Default;
    SourceKind Source = SourceKind::Register;
    unsigned Alternate = 0;
  };
  const auto [DefaultOpcode, Source, AlternateOpcode] =
      StringSwitch<Opcodes>(Name)
          .CaseLower("ABS", {TMS340::ABS, SourceKind::None})
          .CaseLower("NEG", {TMS340::NEG, SourceKind::None})
          .CaseLower("NEGB", {TMS340::NEGB, SourceKind::None})
          .CaseLower("NOT", {TMS340::NOT, SourceKind::None})
          .CaseLower("ADD", {TMS340::ADDrr})
          .CaseLower("ADDC", {TMS340::ADDCrr})
          .CaseLower("ADDK", {TMS340::ADDK, SourceKind::CompactImm})
          .CaseLower("INC", {TMS340::ADDK, SourceKind::ImplicitOne})
          .CaseLower("ADDI",
                     {TMS340::ADDIW, SourceKind::ExtendedImm, TMS340::ADDIL})
          .CaseLower("SUB", {TMS340::SUBrr})
          .CaseLower("SUBB", {TMS340::SUBBrr})
          .CaseLower("SUBK", {TMS340::SUBK, SourceKind::CompactImm})
          .CaseLower("DEC", {TMS340::SUBK, SourceKind::ImplicitOne})
          .CaseLower("SUBI",
                     {TMS340::SUBIW, SourceKind::ExtendedImm, TMS340::SUBIL})
          .CaseLower("CMP", {TMS340::CMPrr})
          .CaseLower("CMPK", {TMS340::CMPK, SourceKind::CompactImm})
          .CaseLower("CMPI",
                     {TMS340::CMPIW, SourceKind::ExtendedImm, TMS340::CMPIL})
          .CaseLower("BTST", {TMS340::BTSTrr, SourceKind::RegisterOrBitIndex,
                              TMS340::BTSTri})
          .CaseLower("AND", {TMS340::ANDrr})
          .CaseLower("ANDI", {TMS340::ANDI, SourceKind::LongImm})
          .CaseLower("ANDN", {TMS340::ANDNrr})
          .CaseLower("ANDNI", {TMS340::ANDI, SourceKind::InvertedLongImm})
          .CaseLower("OR", {TMS340::ORrr})
          .CaseLower("ORI", {TMS340::ORI, SourceKind::LongImm})
          .CaseLower("XOR", {TMS340::XORrr})
          .CaseLower("XORI", {TMS340::XORI, SourceKind::LongImm})
          .CaseLower("CLR", {TMS340::XORrr, SourceKind::ImplicitDestination})
          .CaseLower("DIVS", {TMS340::DIVSrr})
          .CaseLower("DIVU", {TMS340::DIVUrr})
          .CaseLower("MPYS", {TMS340::MPYSrr})
          .CaseLower("MPYU", {TMS340::MPYUrr})
          .CaseLower("SLA", {TMS340::SLArr, SourceKind::RegisterOrShiftCount,
                             TMS340::SLAri})
          .CaseLower("SLL", {TMS340::SLLrr, SourceKind::RegisterOrShiftCount,
                             TMS340::SLLri})
          .CaseLower("SRA", {TMS340::SRArr, SourceKind::RegisterOrShiftCount,
                             TMS340::SRAri})
          .CaseLower("SRL", {TMS340::SRLrr, SourceKind::RegisterOrShiftCount,
                             TMS340::SRLri})
          .CaseLower("RL", {TMS340::RLrr, SourceKind::RegisterOrShiftCount,
                            TMS340::RLri})
          .CaseLower("LMO", {TMS340::LMOrr})
          .CaseLower("MODS", {TMS340::MODSrr})
          .CaseLower("MODU", {TMS340::MODUrr})
          .CaseLower("RMO", {TMS340::RMOrr})
          .CaseLower("MOVX", {TMS340::MOVXrr})
          .CaseLower("MOVY", {TMS340::MOVYrr})
          .CaseLower("ADDXY", {TMS340::ADDXYrr})
          .CaseLower("ADDXYI", {TMS340::ADDXYI, SourceKind::LongImm})
          .CaseLower("SUBXY", {TMS340::SUBXYrr})
          .CaseLower("CMPXY", {TMS340::CMPXYrr})
          .CaseLower("CPW", {TMS340::CPWrr})
          .CaseLower("CVXYL", {TMS340::CVXYLrr})
          .CaseLower("CVSXYL", {TMS340::CVSXYLrr})
          .CaseLower("DRAV", {TMS340::DRAVrr})
          .CaseLower("MOVK", {TMS340::MOVK, SourceKind::CompactImm})
          .CaseLower("MOVI",
                     {TMS340::MOVIW, SourceKind::ExtendedImm, TMS340::MOVIL})
          .Default({0});
  unsigned Opcode = DefaultOpcode;
  if (!Opcode)
    return Error(NameLoc, "unrecognized instruction mnemonic");
  if ((Opcode == TMS340::RMOrr || Opcode == TMS340::ADDXYI ||
       Opcode == TMS340::CVSXYLrr || Opcode == TMS340::CMPK) &&
      !getSTI().hasFeature(TMS340::FeatureTMS34020))
    return Error(NameLoc, "instruction requires: TMS34020");
  const bool HasExplicitSource = Source != SourceKind::None &&
                                 Source != SourceKind::ImplicitOne &&
                                 Source != SourceKind::ImplicitDestination;

  const bool AcceptsFiveBitImmediate =
      Source == SourceKind::RegisterOrShiftCount ||
      Source == SourceKind::RegisterOrBitIndex;
  MCAsmParser &Parser = getParser();
  MCOperand Src;
  SMLoc SrcLoc = Parser.getTok().getLoc(), SrcEnd;
  if (Source == SourceKind::ImplicitOne) {
    Src = MCOperand::createImm(1);
    SrcLoc = SrcEnd = NameLoc;
  } else if (Source == SourceKind::Register) {
    MCRegister Reg;
    if (parseRegister(Reg, SrcLoc, SrcEnd))
      return true;
    Src = MCOperand::createReg(Reg);
  } else if (AcceptsFiveBitImmediate) {
    MCRegister Reg;
    if (tryParseRegister(Reg, SrcLoc, SrcEnd).isSuccess())
      Src = MCOperand::createReg(Reg);
  }
  if (HasExplicitSource && !Src.isValid()) {
    int64_t Imm = 0;
    const bool CanRelocate =
        getSTI().hasFeature(TMS340::FeatureTICOFF) &&
        (Name.equals_insensitive("MOVI") || Name.equals_insensitive("CMPI") ||
         Name.equals_insensitive("SUBI"));
    if (CanRelocate) {
      const MCExpr *Expr;
      if (Parser.parseExpression(Expr))
        return true;
      if (!Expr->evaluateAsAbsolute(Imm,
                                    Parser.getStreamer().getAssemblerPtr()))
        Src = MCOperand::createExpr(Expr);
    } else if (Parser.parseAbsoluteExpression(Imm)) {
      return true;
    }
    if (Source == SourceKind::CompactImm && (Imm < 1 || Imm > 32))
      return Error(SrcLoc, "expected an immediate in the range [1, 32]");
    if (AcceptsFiveBitImmediate) {
      StringRef OperandName = Source == SourceKind::RegisterOrBitIndex
                                  ? "bit index"
                                  : "shift count";
      if (Imm < 0)
        return Error(SrcLoc, Twine(OperandName) + " must be non-negative");
      if (Imm > 31 &&
          Warning(SrcLoc, Twine(OperandName) + " truncated to 5 bits"))
        return true;
      Imm &= 0x1f;
      Opcode = AlternateOpcode;
    }
    if (!Src.isExpr())
      Src = MCOperand::createImm(Imm);
    SrcEnd = Parser.getTok().getLoc();
  }

  MCRegister Dst;
  SMLoc DstLoc, DstEnd;
  if ((HasExplicitSource && Parser.parseComma()) ||
      parseRegister(Dst, DstLoc, DstEnd))
    return true;
  if (Source == SourceKind::ImplicitDestination) {
    Src = MCOperand::createReg(Dst);
    SrcLoc = DstLoc;
    SrcEnd = DstEnd;
  } else if (Src.isReg()) {
    MCRegister Reg = Src.getReg();
    if (matchRegisterFiles(Reg, {SrcLoc, SrcEnd}, Dst, {DstLoc, DstEnd}))
      return true;
    Src = MCOperand::createReg(Reg);
  }
  if (Source == SourceKind::ExtendedImm || Source == SourceKind::LongImm ||
      Source == SourceKind::InvertedLongImm) {
    const bool Relocatable = Src.isExpr();
    int64_t Imm = Relocatable ? 0 : Src.getImm();
    if (!isInt<32>(Imm) && !isUInt<32>(Imm))
      return Error(SrcLoc,
                   Twine(Name.upper()) + " immediate does not fit in 32 bits");
    if (Source == SourceKind::ExtendedImm &&
        parseImmediateWidth(Name, SrcLoc, Imm, AlternateOpcode, Opcode,
                            Relocatable))
      return true;
    if (Source == SourceKind::InvertedLongImm)
      Imm = ~Imm;
    if (!Relocatable)
      Src = MCOperand::createImm(SignExtend64<32>(Imm));
  }
  if (Parser.parseEOL())
    return true;
  if ((Opcode == TMS340::DIVSrr || Opcode == TMS340::DIVUrr) &&
      (Dst == TMS340::A14 || Dst == TMS340::B14) &&
      Warning(DstLoc, "division destination pair includes SP"))
    return true;

  Operands.push_back(std::make_unique<TMS340Operand>(Name, NameLoc, Opcode));
  if (Source != SourceKind::None)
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
  if (Operands.size() > 1)
    Inst.addOperand(
        static_cast<const TMS340Operand &>(*Operands.back()).getValue());
  for (size_t I = 1; I + 1 < Operands.size(); ++I)
    Inst.addOperand(
        static_cast<const TMS340Operand &>(*Operands[I]).getValue());
  const MCInstrDesc &Desc = MII.get(Opcode);
  for (unsigned I = Desc.getNumDefs(), End = Desc.getNumOperands(); I < End;
       ++I) {
    if (int TiedTo = Desc.getOperandConstraint(I, MCOI::TIED_TO); TiedTo >= 0) {
      const MCOperand Tied = Inst.getOperand(TiedTo);
      Inst.insert(Inst.begin() + I, Tied);
    }
  }
  if (isParsingFunctionInlineAsm()) {
    switch (Opcode) {
    case TMS340::SETF:
      if (Inst.getOperand(2).getImm() &&
          (Inst.getOperand(0).getImm() != 32 || Inst.getOperand(1).getImm()))
        return Error(IDLoc,
                     "inline assembly must keep field 1 unsigned and 32 bits");
      break;
    case TMS340::EXGF:
      if (Inst.getOperand(Inst.getNumOperands() - 1).getImm())
        return Error(IDLoc, "inline assembly may only exchange field 0");
      break;
    case TMS340::PUTST:
    case TMS340::POPST:
    case TMS340::RETI:
    case TMS340::RETM:
      return Error(IDLoc, "instruction may replace field 1 in inline assembly");
    }
  }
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

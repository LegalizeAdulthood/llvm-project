//===-- TMS340Debug.cpp - TI COFF debug output
//-----------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "TMS340Debug.h"
#include "MCTargetDesc/TMS340COFFDebug.h"
#include "MCTargetDesc/TMS340MCTargetDesc.h"
#include "TMS340FrameLowering.h"
#include "llvm/ADT/DenseMap.h"
#include "llvm/ADT/DenseSet.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/ADT/SmallString.h"
#include "llvm/ADT/StringSet.h"
#include "llvm/BinaryFormat/Dwarf.h"
#include "llvm/CodeGen/AsmPrinter.h"
#include "llvm/CodeGen/AsmPrinterHandler.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/TargetRegisterInfo.h"
#include "llvm/CodeGen/TargetSubtargetInfo.h"
#include "llvm/IR/DebugInfoMetadata.h"
#include "llvm/IR/Module.h"
#include "llvm/MC/MCAsmInfo.h"
#include "llvm/MC/MCAssembler.h"
#include "llvm/MC/MCContext.h"
#include "llvm/MC/MCExpr.h"
#include "llvm/MC/MCStreamer.h"
#include "llvm/MC/MCSymbol.h"
#include "llvm/Support/MathExtras.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/raw_ostream.h"
#include <optional>

using namespace llvm;
using namespace llvm::TMS340;

namespace {
using Kind = COFFDebugRecord::Kind;

// TI COFF puts the outermost two-bit derivation next to the base type.
enum DerivedType { DT_Pointer = 1, DT_Function = 2 };
enum BaseType {
  Char = 2,
  Short = 3,
  Int = 4,
  Long = 5,
  Float = 6,
  Double = 7,
  UChar = 12,
  UShort = 13,
  UInt = 14,
  ULong = 15
};

struct DebugType {
  uint16_t Code = 0;
  uint16_t Size = 0;
  StringRef TagName;

  bool addDerived(DerivedType Kind);
};

class TMS340Debug : public AsmPrinterHandler {
public:
  explicit TMS340Debug(AsmPrinter &AP) : AP(AP) {}
  void beginModule(Module *Mod) override;
  void beginFunction(const MachineFunction *MF) override;
  void beginInstruction(const MachineInstr *MI) override;
  void markFunctionEnd() override;
  void endFunction(const MachineFunction *MF) override;
  void endModule() override;

private:
  AsmPrinter &AP;
  const Module *M = nullptr;
  StringRef SourceFile;
  SmallVector<COFFDebugRecord, 0> Records;
  DenseMap<const DICompositeType *, DebugType> Tags;
  StringSet<> TagNames;
  std::optional<size_t> FunctionBegin;
  const DISubprogram *SP = nullptr;
  unsigned StartLine = 0;
  unsigned PreviousLine = 0;
  unsigned EndLine = 0;

  StringRef saveName(const Twine &Name);
  StringRef debugName(StringRef Name);
  const MCExpr *address(const MCSymbol *Symbol) const;
  const MCExpr *here() const;
  COFFDebugRecord symbol(Kind K, StringRef Name, const MCExpr *Value,
                         DebugType Type, COFFStorage Storage) const;
  void emit(COFFDebugRecord Record);
  std::optional<DebugType> getType(const DIType *T);
  std::optional<DebugType> getRecordType(const DICompositeType &T);
  void collectVariables(const MachineFunction &MF,
                        SmallVectorImpl<COFFDebugRecord> &Variables);
  void emitGlobals();
};
} // namespace

bool DebugType::addDerived(DerivedType Kind) {
  if (Code & 0xc000)
    return false;
  Code = (Code & 15) | (Kind << 4) | ((Code & 0xfff0) << 2);
  return true;
}

void TMS340Debug::beginModule(Module *Mod) {
  if (Mod->debug_compile_units().empty())
    return;
  M = Mod;
  SourceFile = sys::path::filename(M->getSourceFileName(),
                                   sys::path::Style::windows_backslash);
}

StringRef TMS340Debug::saveName(const Twine &Name) {
  SmallString<32> Buffer;
  return AP.OutContext.allocateString(Name.toStringRef(Buffer));
}

StringRef TMS340Debug::debugName(StringRef Name) {
  return saveName(Twine("_") + Name);
}

const MCExpr *TMS340Debug::address(const MCSymbol *Symbol) const {
  return MCSymbolRefExpr::create(Symbol, AP.OutContext);
}

const MCExpr *TMS340Debug::here() const {
  if (AP.OutStreamer->hasRawTextSupport())
    return nullptr;
  MCSymbol *Label = AP.OutContext.createTempSymbol();
  AP.OutStreamer->emitLabel(Label);
  return address(Label);
}

COFFDebugRecord TMS340Debug::symbol(Kind K, StringRef Name, const MCExpr *Value,
                                    DebugType Type, COFFStorage Storage) const {
  COFFDebugRecord Record{K, SMLoc(), Name};
  Record.Value = Value;
  Record.Type = Type.Code;
  Record.Size = Type.Size;
  Record.Storage = Storage;
  Record.TagName = Type.TagName;
  return Record;
}

void TMS340Debug::emit(COFFDebugRecord R) {
  if (AP.OutStreamer->hasRawTextSupport()) {
    SmallString<96> Buffer;
    raw_svector_ostream OS(Buffer);
    switch (R.RecordKind) {
    case Kind::Symbol:
    case Kind::Member:
      OS << (R.RecordKind == Kind::Member ? "\t.member\t" : "\t.sym\t")
         << R.Name << ',';
      AP.OutContext.getAsmInfo().printExpr(OS, *R.Value);
      OS << ',' << R.Type << ',' << unsigned(R.Storage) << ',' << R.Size;
      if (!R.TagName.empty())
        OS << ',' << R.TagName;
      break;
    case Kind::Tag:
      OS << (R.Type == T_STRUCT ? "\t.stag\t" : "\t.utag\t") << R.Name << ','
         << R.Size;
      break;
    case Kind::EndTag:
      OS << "\t.eos";
      break;
    case Kind::FunctionBegin:
      OS << "\t.func\t" << R.LineNumber;
      break;
    case Kind::FunctionEnd:
      OS << "\t.endfunc\t" << R.LineNumber;
      if (R.RegisterMask || R.FrameSize)
        OS << ',' << R.RegisterMask << ',' << R.FrameSize;
      break;
    case Kind::Line:
      OS << "\t.line\t" << R.LineNumber;
      break;
    default:
      llvm_unreachable("unexpected TI C debug record");
    }
    AP.OutStreamer->emitRawText(OS.str());
  }
  Records.push_back(std::move(R));
}

std::optional<DebugType> TMS340Debug::getType(const DIType *T) {
  if (!T)
    return DebugType{};
  if (const auto *Basic = dyn_cast<DIBasicType>(T)) {
    uint16_t Code;
    const uint64_t Bits = Basic->getSizeInBits();
    switch (Basic->getEncoding()) {
    case dwarf::DW_ATE_signed_char:
      Code = Char;
      break;
    case dwarf::DW_ATE_unsigned_char:
      Code = UChar;
      break;
    case dwarf::DW_ATE_signed:
    case dwarf::DW_ATE_unsigned:
      if (Bits != 16 && Bits != 32)
        return std::nullopt;
      Code = Bits == 16                          ? Short
             : Basic->getName().contains("long") ? Long
                                                 : Int;
      if (Basic->getEncoding() == dwarf::DW_ATE_unsigned)
        Code += 10;
      break;
    case dwarf::DW_ATE_float:
      if (Bits != 32 && Bits != 64)
        return std::nullopt;
      Code = Bits == 32 ? Float : Double;
      break;
    default:
      return std::nullopt;
    }
    return DebugType{Code, uint16_t(Bits), {}};
  }
  if (const auto *Record = dyn_cast<DICompositeType>(T))
    return getRecordType(*Record);
  if (const auto *Sub = dyn_cast<DISubroutineType>(T)) {
    const auto Types = Sub->getTypeArray();
    auto Result = getType(Types.size() ? Types[0] : nullptr);
    if (!Result || !Result->addDerived(DT_Function))
      return std::nullopt;
    Result->Size = 0;
    return Result;
  }
  const auto *Derived = dyn_cast<DIDerivedType>(T);
  if (!Derived)
    return std::nullopt;
  switch (Derived->getTag()) {
  case dwarf::DW_TAG_typedef:
  case dwarf::DW_TAG_const_type:
  case dwarf::DW_TAG_volatile_type:
  case dwarf::DW_TAG_restrict_type:
    return getType(Derived->getBaseType());
  case dwarf::DW_TAG_pointer_type: {
    auto Result = getType(Derived->getBaseType());
    if (!Result || !Result->addDerived(DT_Pointer))
      return std::nullopt;
    Result->Size = 32;
    return Result;
  }
  default:
    return std::nullopt;
  }
}

std::optional<DebugType> TMS340Debug::getRecordType(const DICompositeType &T) {
  const auto TagKind = T.getTag();
  const bool IsUnion = TagKind == dwarf::DW_TAG_union_type;
  // TI COFF uses a structure tag for the instance layout of a C++ class.
  if ((!IsUnion && TagKind != dwarf::DW_TAG_structure_type &&
       TagKind != dwarf::DW_TAG_class_type) ||
      T.isForwardDecl() || !isUInt<16>(T.getSizeInBits()))
    return std::nullopt;
  if (auto It = Tags.find(&T); It != Tags.end())
    return It->second;

  const StringRef Base = T.getName().empty() ? "record" : T.getName();
  StringRef Tag = debugName(Base);
  for (unsigned Suffix = 1; !TagNames.insert(Tag).second; ++Suffix)
    Tag = saveName(Twine("_") + Base + "_" + Twine(Suffix));
  const DebugType Result{IsUnion ? T_UNION : T_STRUCT,
                         uint16_t(T.getSizeInBits()), Tag};
  Tags.try_emplace(&T, Result);

  SmallVector<COFFDebugRecord, 8> Members;
  for (const DINode *Element : T.getElements()) {
    const auto *Member = dyn_cast<DIDerivedType>(Element);
    if (!Member || Member->getTag() != dwarf::DW_TAG_member ||
        Member->isStaticMember() || Member->getName().empty() ||
        !isUInt<16>(Member->getSizeInBits()))
      continue;
    auto Type = getType(Member->getBaseType());
    if (!Type)
      continue;
    Type->Size = Member->getSizeInBits();
    const auto Storage = Member->isBitField() ? C_FIELD
                         : IsUnion            ? C_MOU
                                              : C_MOS;
    Members.push_back(
        symbol(Kind::Member, debugName(Member->getName()),
               MCConstantExpr::create(Member->getOffsetInBits(), AP.OutContext),
               *Type, Storage));
  }

  const size_t TagIndex = Records.size();
  emit(symbol(Kind::Tag, Tag, nullptr, Result, IsUnion ? C_UNTAG : C_STRTAG));
  for (auto &Member : Members)
    emit(std::move(Member));
  COFFDebugRecord End{Kind::EndTag, SMLoc(), {}};
  End.Related = TagIndex;
  emit(std::move(End));
  return Result;
}

void TMS340Debug::collectVariables(
    const MachineFunction &MF, SmallVectorImpl<COFFDebugRecord> &Variables) {
  if (SP->isOptimized())
    return;

  SmallDenseSet<const DILocalVariable *, 8> Seen;
  const auto Add = [&](const MachineFunction::VariableDbgInfo &Info,
                       int64_t Value, COFFStorage Storage) {
    if (Info.Var->getScope() != SP || Info.Var->getName().empty() ||
        Info.Expr->getNumElements() || !Seen.insert(Info.Var).second)
      return;
    if (auto Type = getType(Info.Var->getType()))
      Variables.push_back(symbol(Kind::Symbol, debugName(Info.Var->getName()),
                                 MCConstantExpr::create(Value, AP.OutContext),
                                 *Type, Storage));
  };

  const MachineFrameInfo &MFI = MF.getFrameInfo();
  for (const auto &Info : MF.getInStackSlotVariableDbgInfo()) {
    const int FI = Info.getStackSlot();
    if (MFI.isDeadObjectIndex(FI) ||
        MFI.getStackID(FI) != TargetStackID::Default)
      continue;
    const int64_t Offset = MFI.getObjectOffset(FI) * 8;
    Add(Info, Offset, Info.Var->isParameter() ? C_ARG : C_AUTO);
  }

  const auto &TRI = *MF.getSubtarget().getRegisterInfo();
  const auto &GPRs = *TRI.getRegClass(TMS340::GR32RegClassID);
  for (const auto &Info : MF.getEntryValueVariableDbgInfo()) {
    MCRegister Reg = Info.getEntryValueRegister();
    if (!GPRs.contains(Reg) ||
        llvm::any_of(MF, [&](const MachineBasicBlock &MBB) {
          return llvm::any_of(MBB, [&](const MachineInstr &MI) {
            return MI.modifiesRegister(Reg, &TRI);
          });
        }))
      continue;
    if (Reg == TMS340::B15)
      Reg = TMS340::SP;
    Add(Info, TRI.getEncodingValue(Reg), C_REG);
  }
}

void TMS340Debug::beginFunction(const MachineFunction *MF) {
  if (!M)
    return;
  const Function &F = MF->getFunction();
  SP = F.getSubprogram();
  if (!SP || !SP->getUnit() ||
      SP->getUnit()->getEmissionKind() == DICompileUnit::NoDebug ||
      sys::path::filename(SP->getFilename(),
                          sys::path::Style::windows_backslash) != SourceFile ||
      !SP->getLine() || !isUInt<16>(SP->getLine()))
    return;

  SmallVector<COFFDebugRecord, 8> Variables;
  collectVariables(*MF, Variables);
  DebugType Type = getType(SP->getType()).value_or(DebugType{});
  if (!isCOFFFunction(Type.Code))
    Type.addDerived(DT_Function);
  const MCSymbol *Symbol = AP.getSymbol(&F);
  const size_t FunctionIndex = Records.size();
  emit(symbol(Kind::Symbol, Symbol->getName(), address(Symbol), Type,
              F.hasLocalLinkage() ? C_STAT : C_EXT));

  StartLine = EndLine = SP->getLine();
  PreviousLine = 0;
  FunctionBegin = Records.size();
  COFFDebugRecord Begin{Kind::FunctionBegin, SMLoc(), {}};
  Begin.Related = FunctionIndex;
  Begin.LineNumber = StartLine;
  Begin.Value = address(Symbol);
  emit(std::move(Begin));
  for (auto &Variable : Variables)
    emit(std::move(Variable));
}

void TMS340Debug::beginInstruction(const MachineInstr *MI) {
  if (!FunctionBegin || MI->isMetaInstruction() || MI->isPosition() ||
      MI->getFlag(MachineInstr::FrameSetup))
    return;
  const DILocation *Loc = MI->getDebugLoc().get();
  if (!Loc || Loc->getInlinedAt() ||
      Loc->getScope()->getFile() != SP->getFile())
    return;

  const unsigned Line = Loc->getLine();
  if (Line < StartLine || Line == PreviousLine || !isUInt<16>(Line))
    return;
  PreviousLine = Line;
  EndLine = std::max(EndLine, Line);

  COFFDebugRecord Record{Kind::Line, SMLoc(), {}};
  Record.Value = here();
  Record.LineNumber = Line - StartLine + 1;
  Record.Related = *FunctionBegin;
  emit(std::move(Record));
}

void TMS340Debug::markFunctionEnd() {
  if (!FunctionBegin)
    return;
  const MachineFunction &MF = *AP.MF;
  const MachineFrameInfo &MFI = MF.getFrameInfo();
  COFFDebugRecord End{Kind::FunctionEnd, SMLoc(), {}};
  End.Related = *FunctionBegin;
  End.Value = here();
  End.LineNumber = EndLine;
  if (!TMS340FrameLowering::isInterrupt(MF)) {
    const auto &TRI = *MF.getSubtarget().getRegisterInfo();
    for (const CalleeSavedInfo &Save : MFI.getCalleeSavedInfo())
      End.RegisterMask |= 1u << TRI.getEncodingValue(Save.getReg());
    // Bit 14 marks the saved incoming program-stack pointer. Bit 15
    // describes TI's separate traceback aid, which this frame does not use.
    if (TMS340FrameLowering::savesProgramStackPointer(MF.getFunction()))
      End.RegisterMask |= 1u << 14;
    End.FrameSize = MFI.getStackSize() * 8;
  }
  emit(std::move(End));
  FunctionBegin.reset();
}

void TMS340Debug::endFunction(const MachineFunction *MF) {
  assert(!FunctionBegin && "unterminated TI COFF debug function");
  SP = nullptr;
}

void TMS340Debug::emitGlobals() {
  for (const GlobalVariable &GV : M->globals()) {
    if (GV.isDeclaration() || GV.hasAvailableExternallyLinkage())
      continue;
    SmallVector<DIGlobalVariableExpression *, 1> Infos;
    GV.getDebugInfo(Infos);
    for (const auto *Info : Infos) {
      if (Info->getExpression()->getNumElements())
        continue;
      const auto *Var = Info->getVariable();
      if (Var->getName().empty() || isa<DILocalScope>(Var->getScope()))
        continue;
      if (auto Type = getType(Var->getType())) {
        const MCSymbol *Symbol = AP.getSymbol(&GV);
        emit(symbol(Kind::Symbol, Symbol->getName(), address(Symbol), *Type,
                    GV.hasLocalLinkage() ? C_STAT : C_EXT));
        break;
      }
    }
  }
}

void TMS340Debug::endModule() {
  if (!M)
    return;
  emitGlobals();
  if (MCAssembler *Asm = AP.OutStreamer->getAssemblerPtr())
    appendCOFFDebugRecords(Asm->getWriter(), Records);
  Records.clear();
  Tags.clear();
  TagNames.clear();
  M = nullptr;
}

std::unique_ptr<AsmPrinterHandler>
llvm::createTMS340DebugHandler(AsmPrinter &AP) {
  return std::make_unique<TMS340Debug>(AP);
}

add_llvm_component_group(TMS340)

set(LLVM_TARGET_DEFINITIONS TMS340.td)
llvm_tablegen(TMS340GenAsmWriter.inc -gen-asm-writer)
llvm_tablegen(TMS340GenDAGISel.inc -gen-dag-isel)
llvm_tablegen(TMS340GenDisassemblerTables.inc -gen-disassembler)
llvm_tablegen(TMS340GenInstrInfo.inc -gen-instr-info)
llvm_tablegen(TMS340GenMCCodeEmitter.inc -gen-emitter)
llvm_tablegen(TMS340GenRegisterInfo.inc -gen-register-info)
llvm_tablegen(TMS340GenSubtargetInfo.inc -gen-subtarget)
add_public_tablegen_target(TMS340CommonTableGen)

include_directories(BEFORE
  ${CMAKE_CURRENT_BINARY_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}
  )

add_llvm_target(TMS340CodeGen
  TMS340AsmPrinter.cpp
  TMS340CodeGen.cpp
  TMS340Debug.cpp
  TMS340FrameLowering.cpp

  LINK_COMPONENTS
  AsmPrinter
  CodeGen
  CodeGenTypes
  Core
  MC
  SelectionDAG
  Support
  Target
  TargetParser
  TransformUtils
  TMS340Desc
  TMS340Info

  ADD_TO_COMPONENT
  TMS340
  )

add_subdirectory(AsmParser)
add_subdirectory(Disassembler)
add_subdirectory(MCTargetDesc)
add_subdirectory(TargetInfo)

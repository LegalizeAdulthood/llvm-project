add_llvm_component_library(LLVMTMS340Disassembler
  TMS340Disassembler.cpp

  LINK_COMPONENTS
  MC
  MCDisassembler
  Support
  TMS340Desc
  TMS340Info

  ADD_TO_COMPONENT
  TMS340
  )

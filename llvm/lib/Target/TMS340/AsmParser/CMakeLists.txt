add_llvm_component_library(LLVMTMS340AsmParser
  TMS340AsmParser.cpp

  LINK_COMPONENTS
  MC
  MCParser
  Support
  TMS340Desc
  TMS340Info

  ADD_TO_COMPONENT
  TMS340
  )

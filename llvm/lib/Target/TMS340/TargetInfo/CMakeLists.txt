add_llvm_component_library(LLVMTMS340Info
  TMS340TargetInfo.cpp

  LINK_COMPONENTS
  MC
  Support

  ADD_TO_COMPONENT
  TMS340
  )

add_llvm_component_library(LLVMTMS340Desc
  TMS340COFFObjectWriter.cpp
  TMS340MCTargetDesc.cpp

  LINK_COMPONENTS
  MC
  Support
  TMS340Info

  ADD_TO_COMPONENT
  TMS340
  )

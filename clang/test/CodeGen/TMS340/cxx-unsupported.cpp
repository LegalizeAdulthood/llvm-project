// REQUIRES: tms340-registered-target
// RUN: not %clang --target=tms340-unknown-none -ffreestanding -fexceptions -DTHROW -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=EH
// RUN: not %clang --target=tms340-unknown-none -ffreestanding -frtti -DRTTI -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=RTTI
// RUN: not %clang --target=tms340-unknown-none -ffreestanding -DPRIORITY -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=PRIORITY

#if defined(THROW)
void fail() { throw 1; }
// EH: TMS340 native code emission does not support C++ exceptions
#elif defined(RTTI)
struct Polymorphic {
  virtual int run();
};
int Polymorphic::run() { return 0; }
// RTTI: TMS340 native code emission does not support C++ RTTI
#elif defined(PRIORITY)
__attribute__((constructor(101))) void early() {}
// PRIORITY: TMS340 supports only default-priority constructors without COMDAT
#endif

// REQUIRES: tms340-registered-target
// DEFINE: %{cc} = %clang --target=tms340-unknown-none -ffreestanding -fno-crash-diagnostics -O2 -Wno-atomic-alignment
// RUN: not %{cc} -mcpu=tms34010 -DATOMIC_LOAD -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=ATOMIC --implicit-check-not="error in backend"
// RUN: not %{cc} -mcpu=tms34020 -DATOMIC_RMW -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=ATOMIC --implicit-check-not="error in backend"
// RUN: not %{cc} -DTHREAD_FENCE -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=ATOMIC --implicit-check-not="error in backend"
// RUN: not %{cc} -DSIGNAL_FENCE -S %s -o %t.s 2>&1 | FileCheck %s --check-prefix=ATOMIC --implicit-check-not="error in backend"
// RUN: not %{cc} -DSYNC_FENCE -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=ATOMIC --implicit-check-not="error in backend"
// RUN: not %{cc} -DTHREAD_LOCAL -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=TLS
// RUN: not %{cc} -DDYNAMIC_STACK -c %s -o %t.obj 2>&1 | FileCheck %s --check-prefix=STACK --implicit-check-not="error in backend"
// RUN: %{cc} -DATOMIC_LOAD -S -emit-llvm %s -o - | FileCheck %s --check-prefix=IR

// ATOMIC: error: TMS340 native code emission does not support atomics or fences
// TLS: error: thread-local storage is not supported for the current target
// STACK: error: TMS340 native code emission does not support dynamic stack allocation
// IR: call void @__atomic_load

#if defined(ATOMIC_LOAD)
int load(_Atomic(int) *p) { return *p; }
#elif defined(ATOMIC_RMW)
int fetch_add(int *p) { return __atomic_fetch_add(p, 1, __ATOMIC_SEQ_CST); }
#elif defined(THREAD_FENCE)
void fence(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }
#elif defined(SIGNAL_FENCE)
void fence(void) { __atomic_signal_fence(__ATOMIC_SEQ_CST); }
#elif defined(SYNC_FENCE)
void fence(void) { __sync_synchronize(); }
#elif defined(THREAD_LOCAL)
_Thread_local int tls;
#elif defined(DYNAMIC_STACK)
int vla(unsigned n) {
  volatile int values[n];
  values[0] = 1;
  return values[n - 1];
}
#endif

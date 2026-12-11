// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -x c++ -O2 -S %s -o - | FileCheck %s
// CHECK-DAG: CALLA ___tms34082_fixsfsi
// CHECK-DAG: CALLA ___tms34082_fixdfsi
// CHECK-DAG: CALLA ___tms34082_floatsisf
// CHECK-DAG: CALLA ___tms34082_floatsidf
// CHECK-DAG: CALLA ___tms34082_truncdfsf2
// CHECK-DAG: CALLA ___tms34082_extendsfdf2
// CHECK-DAG: CALLA ___fixunssfsi
// CHECK-DAG: CALLA ___fixunsdfsi
// CHECK-DAG: CALLA ___floatunsisf
// CHECK-DAG: CALLA ___floatunsidf

#ifdef __cplusplus
#define PREFIX cpp_
extern "C" {
#elif defined(TEST_REFERENCE)
#define PREFIX ref_
#else
#define PREFIX c_
#endif

#define CAT(A, B) A##B
#define JOIN(A, B) CAT(A, B)

int JOIN(PREFIX, f_to_i)(float x) { return (int)x; }
int JOIN(PREFIX, d_to_i)(double x) { return (int)x; }
float JOIN(PREFIX, i_to_f)(int x) { return (float)x; }
double JOIN(PREFIX, i_to_d)(int x) { return (double)x; }
float JOIN(PREFIX, d_to_f)(double x) { return (float)x; }
double JOIN(PREFIX, f_to_d)(float x) { return (double)x; }
unsigned JOIN(PREFIX, f_to_u)(float x) { return (unsigned)x; }
unsigned JOIN(PREFIX, d_to_u)(double x) { return (unsigned)x; }
float JOIN(PREFIX, u_to_f)(unsigned x) { return (float)x; }
double JOIN(PREFIX, u_to_d)(unsigned x) { return (double)x; }

#ifdef __cplusplus
}
#endif

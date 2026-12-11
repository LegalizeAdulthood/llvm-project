// REQUIRES: tms340-registered-target
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -x c++ -O2 -S %s -o - | FileCheck %s
// RUN: %clang --target=tms340-unknown-none -mcpu=tms34020 -mfpu=tms34082 -ffp-model=strict -O2 -S %s -o - | FileCheck %s --check-prefix=STRICT --implicit-check-not=___tms34082_
// STRICT: CALLA ___{{(le|ge|eq|ne|lt|gt)sf2}}
// CHECK-DAG: CALLA ___tms34082_lesf2
// CHECK-DAG: CALLA ___tms34082_gesf2
// CHECK-DAG: CALLA ___tms34082_ledf2
// CHECK-DAG: CALLA ___tms34082_gedf2

#if defined(__cplusplus)
#define FLOAT_NAME cpp_cmp_f
#define DOUBLE_NAME cpp_cmp_d
extern "C" {
#elif defined(TEST_REFERENCE)
#define FLOAT_NAME ref_cmp_f
#define DOUBLE_NAME ref_cmp_d
#else
#define FLOAT_NAME c_cmp_f
#define DOUBLE_NAME c_cmp_d
#endif

#define PREDICATES(a, b)                                                       \
  (((a) == (b)) | (((a) != (b)) << 1) | (((a) < (b)) << 2) |                   \
   (((a) <= (b)) << 3) | (((a) > (b)) << 4) | (((a) >= (b)) << 5) |            \
   (__builtin_isunordered(a, b) << 6))

unsigned FLOAT_NAME(float a, float b) { return PREDICATES(a, b); }
unsigned DOUBLE_NAME(double a, double b) { return PREDICATES(a, b); }

#ifdef __cplusplus
}
#endif

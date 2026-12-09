// REQUIRES: tms340-registered-target
// RUN: %clang_cc1 -triple tms340-unknown-none -emit-llvm -verify=Dbl %s -o %t
// RUN: %clang_cc1 -triple tms340-unknown-none -DRECORD -emit-llvm -verify=Rec %s -o %t

struct Record {
  int value;
};

#ifndef RECORD
double read_double(__builtin_va_list args) {
  return __builtin_va_arg(args, double); // Dbl-error {{TMS340 va_arg type}}
}
#else
struct Record read_record(__builtin_va_list args) {
  return __builtin_va_arg(args, struct Record); // Rec-error {{TMS340 va_arg type}}
}
#endif

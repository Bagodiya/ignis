#include <stdint.h>
#include <stdio.h>

void ignis_print_int(int64_t value) { printf("%lld\n", (long long)value); }

void ignis_print_float(double value) { printf("%g\n", value); }

void ignis_print_bool(int64_t value) {
  printf("%s\n", value ? "true" : "false");
}

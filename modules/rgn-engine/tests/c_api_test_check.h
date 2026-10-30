#pragma once

#include <stdio.h>

// CHECK supplies its unexpanded expression text as a string literal. Compose the caller's
// source line and that text at compile time; percent signs remain data. The borrowed stream
// is evaluated once and written synchronously by one fputs call, without retaining or closing it.
#define RGN_TEST_CHECK_LINE_IMPL(value) #value
#define RGN_TEST_CHECK_LINE(value) RGN_TEST_CHECK_LINE_IMPL(value)
#define RGN_TEST_CHECK_FAILURE(stream, expression_text)                                            \
    fputs("line " RGN_TEST_CHECK_LINE(__LINE__) ": " expression_text "\n", (stream))

// The argument is evaluated once before this function, even if an earlier check failed.
// Boolean test results accumulate without skipping later API calls or clearing a prior failure.
static inline void rgn_test_accumulate(int* ok, int condition) {
    *ok = condition && *ok;
}

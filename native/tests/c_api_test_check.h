#pragma once

// The argument is evaluated once before this function, even if an earlier check failed.
// Boolean test results accumulate without skipping later API calls or clearing a prior failure.
static inline void bts_test_accumulate(int* ok, int condition) {
    *ok = condition && *ok;
}

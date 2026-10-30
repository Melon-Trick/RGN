#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "c_api_test_check.h"

#define RGN_TEST_UNEXPANDED_VALUE 7919
#define EMIT_RAW(stream, value) RGN_TEST_CHECK_FAILURE(stream, #value)

static int matches(FILE* stream, long source_line, const char* suffix) {
    if (fflush(stream) != 0)
        return 0;
    if (fseek(stream, 0, SEEK_SET) != 0)
        return 0;
    char text[256] = {0};
    const char prefix[] = "line ";
    const size_t prefix_size = sizeof(prefix) - 1;
    if (!fgets(text, sizeof(text), stream) || strncmp(text, prefix, prefix_size) != 0)
        return 0;
    char* tail = NULL;
    const long line = strtol(text + prefix_size, &tail, 10);
    return line == source_line && strcmp(tail, suffix) == 0 && fgetc(stream) == EOF;
}

static int percent_text(const char* path) {
    FILE* stream = fopen(path, "w+b");
    if (!stream)
        return 0;
    const long line = __LINE__ + 1;
    RGN_TEST_CHECK_FAILURE(stream, "value %n %s stays data");
    int ok = matches(stream, line, ": value %n %s stays data\n");
    ok &= fclose(stream) == 0;
    return ok;
}

static int unexpanded_expression(const char* path) {
    FILE* stream = fopen(path, "w+b");
    if (!stream)
        return 0;
    const long line = __LINE__ + 1;
    EMIT_RAW(stream, RGN_TEST_UNEXPANDED_VALUE);
    int ok = matches(stream, line, ": RGN_TEST_UNEXPANDED_VALUE\n");
    ok &= fclose(stream) == 0;
    return ok;
}

static FILE* select_stream(FILE* stream, int* selections) {
    ++*selections;
    return stream;
}

static int single_stream_evaluation(const char* path) {
    FILE* stream = fopen(path, "w+b");
    if (!stream)
        return 0;
    int selections = 0;
    const long line = __LINE__ + 1;
    RGN_TEST_CHECK_FAILURE(select_stream(stream, &selections), "stream selected once");
    int ok = matches(stream, line, ": stream selected once\n") && selections == 1;
    ok &= fclose(stream) == 0;
    return ok;
}

static int empty_text(const char* path) {
    FILE* stream = fopen(path, "w+b");
    if (!stream)
        return 0;
    const long line = __LINE__ + 1;
    RGN_TEST_CHECK_FAILURE(stream, "");
    int ok = matches(stream, line, ": \n");
    ok &= fclose(stream) == 0;
    return ok;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fputs("Expected a writable capture-file path\n", stderr);
        return EXIT_FAILURE;
    }
    int ok = percent_text(argv[1]);
    ok &= unexpanded_expression(argv[1]);
    ok &= single_stream_evaluation(argv[1]);
    ok &= empty_text(argv[1]);
    ok &= remove(argv[1]) == 0;
    fputs(ok ? "C check diagnostic contracts passed (4 cases)\n"
             : "C check diagnostic contracts failed\n",
          ok ? stdout : stderr);
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}

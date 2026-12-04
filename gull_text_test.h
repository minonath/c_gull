#ifndef _GULL_TEXT_TEST_H
#define _GULL_TEXT_TEST_H 1

#include "gull_text.h"

void gull_text_test() {
    page * _process = _page_allocate_process(_PAGE_SIZE_4K, 12);
    _thread_initial_cache(_process);

    page * _thread = _page_allocate_thread(_process);
    _thread_initial_cache(_thread);

    char _test[] = "Test Escaped: \\x09\t\\t \\x55 好\\u597D";
    _text_initial_scan(_thread, 0, 0, _test, strlen(_test));

    for (;;) {
        int _a = _text_read_char(_thread);
        if (_a == -1) break;
        if (_a > 127) {
            printf("(%d)", _a);
        } else {
            printf("%c", (char) _a);
        }
    }
    printf("\n");

    _text_initial_scan(_thread, fopen("gull_text_test.h", "r"), 0, 0, 0);

    for (;;) {
        int _a = _text_read_char(_thread);
        if (_a == -1) break;
        if (_a > 127) {
            printf("(%d)", _a);
        } else {
            printf("%c", (char) _a);
        }
    }
    printf("\n");

    printf("%zu\n", _thread->_page_used);
    _text_clean_scan(_thread);
    _thread_release_cache(_thread);
    printf("%zu\n", _thread->_page_used);
}

#endif

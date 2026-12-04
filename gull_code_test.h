#ifndef _GULL_CODE_TEST_H
#define _GULL_CODE_TEST_H 1

#include "gull_code.h"
#include "gull_code_string.h"

static void _code_to_string_t(
        page * _thread, atom * _keywords, atom * _code, size_t _comment) {
    _cache_clear(_thread->_scan_string);
    _code_to_string(_thread, _keywords, _code, _comment);
    _cache_push_uint8(_thread, _thread->_scan_string, 0);
}

static void _code_to_structure_t(
        page * _thread, atom * _keywords, atom * _code, size_t _count) {
    _cache_clear(_thread->_scan_string);
    _code_to_structure(_thread, _keywords, _code, _count);
    _cache_push_uint8(_thread, _thread->_scan_string, 0);
}

#define _CODE_TEST_LOOP(test) {                                              \
    _text_initial_scan(_thread, 0, 0, test, (size_t) strlen(test));          \
    _code_analyze(_thread);                                                  \
    _code_to_string_t(                                                       \
        _thread, _process->_uniform_keywords, _thread->_scan_keep, 0);       \
    printf("<< %zu >> %s\n\n",                                               \
        _atom_get_extra_used(_thread->_scan_string),                         \
        _atom_get_extra_address(_thread->_scan_string));                     \
    _code_to_string_t(                                                       \
        _thread, _process->_uniform_keywords, _thread->_scan_keep, 1);       \
    printf("<< %zu >> %s\n\n",                                               \
        _atom_get_extra_used(_thread->_scan_string),                         \
        _atom_get_extra_address(_thread->_scan_string));                     \
    _code_to_structure_t(                                                    \
        _thread, _process->_uniform_keywords, _thread->_scan_keep, 0);       \
    printf("%s\n\n", _atom_get_extra_address(_thread->_scan_string));        \
}

void gull_code_test() {
    page * _process = _page_allocate_process(_PAGE_SIZE_4K, 12);
    _thread_initial_cache(_process);

    atom * _base = (atom *) &_process->_uniform_base;
    _atom_set_info(_base, _TYPE_INFO_HALF);
    _atom_set_reference(_base, 0);
    _atom_set_type(_base, _TYPE_BASE);

    _process->_uniform_builtins = _page_allocate_thread(_process);
    _thread_initial_cache(_process->_uniform_builtins);

    char * _test[] = {
        (char *) _KEYWORD_ACCESS, ".", "hello test",
        (char *) _KEYWORD_ASSIST, "/",
        (char *) _KEYWORD_CANCEL, "//",
        (char *) _KEYWORD_SEPARATOR, "_", " "};
    _keyword_initial(_process, _test, 10);

    page * _thread = _page_allocate_thread(_process);
    _thread_initial_cache(_thread);
    _code_analyze_prepare(_thread);

    char _test0[] = "(#abc /    def #igh)";
    _CODE_TEST_LOOP(_test0);

    char _test1[] =
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "meow hello test woof // "
        "####(#www.meep.com)hello test\\n\nABC\t"
        "Gull  (say <)@(hellohello\\worldworld).once"
        "/\n\n       (`// hello `` ``` h `` `` test```` ` ``(``` 你好"
    ;
    _CODE_TEST_LOOP(_test1);

    char _test2[] = " ```))) meow ";
    _CODE_TEST_LOOP(_test2);

    char _test3[] = "woof```hello``````good ``` `hello test`";
    _CODE_TEST_LOOP(_test3);

    char _test4[] = "hello ` //```test meow````````` one ``` ```.```` ```";
    _CODE_TEST_LOOP(_test4);
    /*
    char _test5[] =
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
        "1234567890abcdefghijklmnopqrstuvwxyz () (-(wqw)-)"
    ;
    _CODE_TEST_LOOP(_test5);
    */
    printf("level:%zu max:%zu piece:%zu\n",
        _process->_scan_level, _process->_scan_max, _process->_scan_piece);
}

#endif

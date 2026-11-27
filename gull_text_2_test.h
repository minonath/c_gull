#ifndef _GULL_TEXT_2_TEST_H
#define _GULL_TEXT_2_TEST_H 1

#include "gull_text_2.h"

void _print_atom(page * _process, atom * _scan, atom * _buffer, atom * _target, size_t _comment) {
    _cache_clear(_buffer);
    atom * _result = _atom_to_string(_process, _process->_uniform_keywords, _scan, _buffer, _target, _comment);
    if (_atom_get_type(_result) == _TYPE_TEXT)
        printf("test %s\n", _atom_get_extra_address(_result));
    else
        printf("test %s\n", _atom_get_brief_address(_result));
}

void gull_text_2_test() {
    char * _test[] = {(char *) _KEYWORD_SEPARATOR, " ", "\ueeee", "0"};

    page * _process = _page_allocate_process(_PAGE_SIZE_4K, 12);
    atom * _base = (atom *) &_process->_uniform_base;
    _atom_set_info(_base, _TYPE_INFO_HALF);
    _atom_set_reference(_base, 0);
    _atom_set_type(_base, _TYPE_BASE);
    _process->_uniform_builtins = _page_allocate_thread(_process);
    _process->_uniform_keywords = _keyword_initial(
        _process->_uniform_builtins, 0, 0, 0, 0, _test, 4);
    _process->_uniform_dot = _keyword_dot(_process->_uniform_keywords);

    _singature_initial(&_process->_signature_generator);
    _signature_string(&_process->_signature_generator, _process->_thread_signature);

    atom * _t1 = _text_build(_process, 15, 0, "hello meow 1234567890");
    printf("%s\n", _atom_get_brief_address(_t1));
    atom * _t2 = _text_build(
        _process, 20, 0, "hruwfworfbwregihwurbqlweuhrqweb--fsdfg2i");
    printf("%s\n", _atom_get_extra_address(_t2));
    atom * _t3 = _text_clone(_process, _t2);
    printf("%s\n", _atom_get_extra_address(_t3));

    atom * _scan = _scan_allocate(_process);
    printf("#####%ld\n", _scan_string(
        _process, _scan, "hello\\ueeeeworld_test", 15));
    // 如果 \ueeee 不在可打印文本里，关键词会被当做 \\ueeee

    /*
    atom * _buffer = _cache_allocate(_process, sizeof(size_t));
    for (size_t _i = 0; _i < 5; _i ++) {
        printf("还需输入 %ld 次\n", 5 - _i);
        for (;;) {
            int _c = getchar();
            if (_c == '\n') {
                break;
            }
            _cache_push_uint8(_process, _buffer, _c);
        }
        size_t _s = _scan_string_buffer(_process, 0, _buffer);
        printf("%ld\n", _s);
    }
    //*/

    atom * _buffer = _cache_allocate(_process, 0);
    _print_atom(_process, _scan, _buffer, (atom *) _process, 0);
    _print_atom(_process, _scan, _buffer, (atom *) &_process->_uniform_base, 0);

    atom * _int32 = _page_allocate_single(_process);
    _atom_set_info(_int32, _TYPE_INFO_HALF);
    _atom_set_type(_int32, _TYPE_INTEGER);
    _atom_set_type(_int32, _TYPE_UNSIGNED_LONG_64);
    _atom_set_uint64(_int32, 18446744073709551615);
    _print_atom(_process, _scan, _buffer, _int32, 0);
    
    atom * _float32 = _page_allocate_single(_process);
    _atom_set_info(_float32, _TYPE_INFO_HALF);
    _atom_set_type(_float32, _TYPE_FLOAT);
    _atom_set_float(_float32, 2550e8f);
    _print_atom(_process, _scan, _buffer, _float32, 0);

    _atom_set_float(_float32, 123456789.f);
    _print_atom(_process, _scan, _buffer, _float32, 0);

    _atom_set_float(_float32, 0.00000155f);
    _print_atom(_process, _scan, _buffer, _float32, 0);

    _atom_set_float(_float32, 0.0f / 0.0f);
    _print_atom(_process, _scan, _buffer, _float32, 0);

#if (defined(__LP64__) && __LP64__) || (defined(_LP64) && _LP64)
    _atom_set_type(_float32, _TYPE_DOUBLE_64);
    _atom_set_double(_float32, 987654321.123456789);
    _print_atom(_process, _scan, _buffer, _float32, 0);

    _atom_set_double(_float32, 123e-88);
    _print_atom(_process, _scan, _buffer, _float32, 0);

    _atom_set_double(_float32, 1234);
    _print_atom(_process, _scan, _buffer, _float32, 0);

    _atom_set_double(_float32, 999111333666888444.222f);
    _print_atom(_process, _scan, _buffer, _float32, 0);
#endif

    atom * _cursor = _code_line(_process);
    atom * _keep = _cursor;
    atom * _assist = _cache_allocate(_process, sizeof(size_t));
    atom * _words = _cache_allocate(_process, sizeof(size_t));
    size_t _level = 0, _max = 0, _piece = 0;
    char * _in = "(hello @.world.jjj ` \n `) \n..\n   dddd";
    _cache_push_multi(_process, _scan_byte(_scan), 1, strlen(_in), _in);
    _code_analyze(
        _process, _scan_text(_scan), _scan_unicode(_scan), _scan_byte(_scan), 0,
        _process->_uniform_charset, _process->_uniform_charset_size,
        _process->_uniform_range, _process->_uniform_range_size,
        _process->_uniform_keywords, _scan_analyze(_scan), _scan_temp(_scan),
        &_cursor, _assist, _words, &_level, &_max, &_piece);

    _print_atom(_process, _scan, _buffer, _keep, 1);
}

#endif

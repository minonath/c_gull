#ifndef _GULL_TEXT_2
#define _GULL_TEXT_2 1

#include "gull_text_half.h"

static atom * _atom_to_string_full(page * _thread, atom * _keywords,
        atom * _scan, atom * _string, atom * _atom, size_t _comment) {

    switch (_atom_get_type(_atom)) {
        case _TYPE_KEYWORDS:
            break;
        case _TYPE_LINE:
        case _TYPE_TAIL:
        case _TYPE_EXECUTE:
        case _TYPE_SEQUENCE:
        case _TYPE_SYNCHRONIC:
        case _TYPE_STATIC:
        case _TYPE_QUICK:
        case _TYPE_COMMENT:
        case _TYPE_EXPLAIN:
        case _TYPE_INTERPRET:
        case _TYPE_EXTEND:
        case _TYPE_EXTEND_EXPLAIN:
        case _TYPE_EXTEND_INTERPRET:
        case _TYPE_MARK:
        case _TYPE_JUMP:
        case _TYPE_RETURN:
        case _TYPE_PHRASE:
        case _TYPE_ACCESS:
        case _TYPE_GOTO:
            _code_to_string(_thread, _keywords, _string, _atom, _comment);
            break;
        case _TYPE_BRIEF_32:
        case _TYPE_TEXT:
        case _TYPE_BYTES:
        case _TYPE_CACHE:
        case _TYPE_CLOCK_32:

        case _TYPE_PAIR:
        case _TYPE_STRUCTURE:
        case _TYPE_SHARED:
            break;
    }
    return _text_build_auto(_thread, _scan, _string);
}

// 将原子转换为文本
static atom * _atom_to_string(page * _thread, atom * _keywords,
        atom * _scan, atom * _string, atom * _atom, size_t _comment) {
    switch(_atom_get_info(_atom)) {
        case _TYPE_INFO_RECYCLE:
            printf("已回收原子不能使用\n");
            raise(SIGABRT);

        case _TYPE_INFO_PAGE:
            _CODE_TO_STRING_DEFAULT(_KEYWORD_EXECUTE_L);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_INTERPRET);
            _ATOM_TO_STRING_WRAP("thread", 6);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _ATOM_TO_STRING_WRAP(((page *) _atom)->_thread_signature, 15);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_EXECUTE_R);
            return _text_build_auto(_thread, _scan, _string);

        case _TYPE_INFO_MISC:
            printf("未知原子正常情况下无法获得\n");
            raise(SIGABRT);

        case _TYPE_INFO_HALF:
            return _atom_to_string_half(_thread, _keywords, _scan, _string, _atom);

        case _TYPE_INFO_FULL:
            return _atom_to_string_full(_thread, _keywords, _scan, _string, _atom, _comment);

        #if (defined(__LP64__) && __LP64__) || (defined(_LP64) && _LP64)
        case _TYPE_INFO_BRIEF_64:
        case _TYPE_INFO_CLOCK_64:
        #else
        case _TYPE_INFO_LONG_32:
        case _TYPE_INFO_UNSIGNED_LONG_32:
        case _TYPE_INFO_DOUBLE_32:
        #endif
    }
    return 0;
}

static atom * _text_output(page * _thread, atom * _atom) {
}

static atom * _text_clone(page * _thread, atom * _text) {
    size_t _info = _atom_get_info(_text);
    char * _address;
    size_t _size, _protect;

    #if (defined(__LP64__) && __LP64__) || (defined(_LP64) && _LP64)
        if (_info == _TYPE_INFO_BRIEF_64) {
            _protect = _atom_get_brief_protect(_text);
            _address = _atom_get_brief_address(_text);
            _size = _text_brief_count(_address);
            return _text_build(_thread, _size, _protect, _address);
        } else
    #endif
    if (_info == _TYPE_INFO_FULL) {
        #if !((defined(__LP64__) && __LP64__) || (defined(_LP64) && _LP64))
            if (_atom_get_type(_text) == _TYPE_BRIEF) {
                _protect = _atom_get_brief_protect(_text);
                _address = _atom_get_brief_address(_text);
                _size = _text_brief_count(_address);
                return _text_build(_thread, _size, _protect, _address);
            } else
        #endif
        if (_atom_get_type(_text) == _TYPE_TEXT) {
            _protect = _atom_get_text_protect(_text);
            _address = _atom_get_extra_address(_text);
            _size = _atom_get_extra_used(_text);
            return _text_build(_thread, _size, _protect, _address);
        }
    }

    atom * _scan = _scan_allocate(_thread);
    atom * _buffer = _cache_allocate(_thread, 0);
    atom * _result = _atom_to_string(_thread, _thread->_page_main->_uniform_keywords, _scan, _buffer, _text, 0);
    _scan_release(_thread, _scan);
    _cache_release_direct(_thread, _scan);
    return _result;
}

#endif

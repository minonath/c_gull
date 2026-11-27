#ifndef _GULL_TEXT_HALF
#define _GULL_TEXT_HALF 1

#include "gull_code_string.h"

// 输出时会因为与关键词相同导致被文本符号包裹，采用小技巧解除
#define _DECIMAL_POINT '.'

static inline atom * _scan_allocate(page * _thread) {
    atom * _scan = _page_allocate_double(_thread);
    _atom_set_info(_scan, _TYPE_INFO_MISC);
    _atom_set_a1_2(_scan, _cache_allocate(_thread, sizeof(size_t)));
    _atom_set_a2(_scan, _cache_allocate(_thread, sizeof(size_t)));
    _atom_set_a3(_scan, _cache_allocate(_thread, sizeof(size_t)));
    _atom_set_a4(_scan, _cache_allocate(_thread, sizeof(size_t)));
    _atom_set_a5(_scan, _cache_allocate(_thread, sizeof(size_t)));
    _atom_set_a6(_scan, _cache_allocate(_thread, sizeof(size_t)));
    return _scan;
}

#define _scan_extra _atom_get_a1_2
#define _scan_text _atom_get_a2
#define _scan_unicode _atom_get_a3
#define _scan_byte _atom_get_a4
#define _scan_analyze _atom_get_a5
#define _scan_temp _atom_get_a6

static inline void _scan_release(page * _thread, atom * _scan) {
    _cache_release_direct(_thread, _scan_extra(_scan));
    _cache_release_direct(_thread, _scan_text(_scan));
    _cache_release_direct(_thread, _scan_unicode(_scan));
    _cache_release_direct(_thread, _scan_byte(_scan));
    _cache_release_direct(_thread, _scan_analyze(_scan));
    _cache_release_direct(_thread, _scan_temp(_scan));
    _page_release_double(_thread, _scan);
}

static inline size_t _scan_string(
        page * _thread, atom * _scan, char * _buffer, size_t _length) {
    if (_length == 0) return 1;

    page * _main = _thread->_page_main;
    _cache_push_multi(_thread, _scan_byte(_scan), 1, _length, _buffer);
    size_t _type, _count = 0, _max = 0, _piece = 0;
    atom * _cache;
    for (; ; ) {
        _type = _keyword_analyze(_thread, _scan_text(_scan),
            _scan_unicode(_scan), _scan_byte(_scan), 0,
            _main->_uniform_charset, _main->_uniform_charset_size,
            _main->_uniform_range, _main->_uniform_range_size,
            _main->_uniform_keywords, _scan_analyze(_scan), _scan_temp(_scan));
        _cache = _type == _KEYWORD_TEXT ? _scan_temp(_scan) : _scan_analyze(_scan);
        if (_type == _KEYWORD_EOF) {
            if (_count != -1 && _count > _max) _max = _count;
            return _piece == 1 ? 0 : _max + 1;
        } else if (_type == _KEYWORD_SEPARATOR) {
            _piece += 2;
            if (_count != -1 && _count > _max) _max = _count;
            _count = 0;
        } else if (_type == _KEYWORD_WORD && _count != -1) {
            _piece += 2;
            _count += 1;
        } else {
            if (_type == _KEYWORD_TEXT) {
                _piece |= 1;
            } else {
                _piece += 2;
            }
            if (_count != -1 && _count > _max) _max = _count;
            _count = -1;
        }
        _cache_clear(_cache);
    }
}

static void _atom_to_string_wrap(
        page * _thread, atom * _keywords, atom * _scan,
        atom * _string, char * _data, size_t _length) {
    size_t _time = _scan_string(_thread, _scan, _data, _length);

    if (_time) {
        _CODE_TO_STRING_WORDS(_time);
        _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
        _cache_push_multi(_thread, _string, 0, _length, _data);
        _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
        _CODE_TO_STRING_WORDS(_time);
    } else {
        _cache_push_multi(_thread, _string, 0, _length, _data);
    }
}

#define _ATOM_TO_STRING_WRAP(data, length)                                       \
    _atom_to_string_wrap(_thread, _keywords, _scan, _string, data, length)

static atom * _text_build_auto(page * _thread, atom * _scan, atom * _buffer) {
    return _text_build(_thread, _atom_get_extra_used(_buffer),
        _scan_string(_thread, _scan, 
            _atom_get_extra_address(_buffer),
            _atom_get_extra_used(_buffer)),
        _atom_get_extra_address(_buffer));
}

static uint64_t _cache_to_number_meow[20] = {
    1,
    10,
    100, // 256
    1000,
    10000, // 65,536
    100000,
    1000000,
    10000000,
    100000000,
    1000000000, // 4,294,967,296
    10000000000,
    100000000000,
    1000000000000,
    10000000000000,
    100000000000000,
    1000000000000000,
    10000000000000000,
    100000000000000000,
    1000000000000000000, // 注意有符号会少一位
    10000000000000000000UL}; // 18446744073709551616

#define _CACHE_PUSH_NUMBER_S(type, count)                                     \
static void _cache_push_number_int##type(                                     \
        page * _thread, atom * _string, int##type##_t _input) {               \
    if (_input < 0) {                                                         \
        _input = - _input;                                                    \
        _cache_push_uint8(_thread, _string, '-');                             \
    }                                                                         \
    int _boolean = 0;                                                         \
    for (int _i = count; _i > 0; _i --) {                                     \
        int##type##_t _m = _cache_to_number_meow[_i];                         \
        char _p = '0';                                                        \
        while (_input >= _m) {                                                \
            _input -= _m;                                                     \
            _p += 1;                                                          \
        }                                                                     \
        if (_p == '0') {                                                      \
            if (_boolean) {                                                   \
                _cache_push_uint8(_thread, _string, '0');                     \
            }                                                                 \
        } else {                                                              \
            _boolean = 1;                                                     \
            _cache_push_uint8(_thread, _string, _p);                          \
        }                                                                     \
    }                                                                         \
    _cache_push_uint8(_thread, _string, _input + '0');                        \
}

_CACHE_PUSH_NUMBER_S(8, 2)
_CACHE_PUSH_NUMBER_S(16, 4)
_CACHE_PUSH_NUMBER_S(32, 9)
_CACHE_PUSH_NUMBER_S(64, 18)

#define _CACHE_PUSH_NUMBER_U(type, count)                                     \
static void _cache_push_number_uint##type(                                    \
        page * _thread, atom * _string, uint##type##_t _input) {              \
    int _boolean = 0;                                                         \
    for (int _i = count; _i > 0; _i --) {                                     \
        uint##type##_t _m = _cache_to_number_meow[_i];                        \
        char _p = '0';                                                        \
        while (_input >= _m) {                                                \
            _input -= _m;                                                     \
            _p += 1;                                                          \
        }                                                                     \
        if (_p == '0') {                                                      \
            if (_boolean) {                                                   \
                _cache_push_uint8(_thread, _string, '0');                     \
            }                                                                 \
        } else {                                                              \
            _boolean = 1;                                                     \
            _cache_push_uint8(_thread, _string, _p);                          \
        }                                                                     \
    }                                                                         \
    _cache_push_uint8(_thread, _string, _input + '0');                        \
}

_CACHE_PUSH_NUMBER_U(8, 2)
_CACHE_PUSH_NUMBER_U(16, 4)
_CACHE_PUSH_NUMBER_U(32, 9)
_CACHE_PUSH_NUMBER_U(64, 19)

static void _cache_push_number_round(page * _thread, atom * _string) {
    char * _a = _atom_get_extra_address(_string);
    size_t _s = _atom_get_extra_used(_string) - 1, _g;

    if (_a[_s] >= '5') { // 进位
        for (_s --; _s > 0; _s --) {
            if (_a[_s] == _DECIMAL_POINT) { // 二次循环
                _g = _s;
                for (_s --; _s > 0; _s --) {
                    if (_a[_s] != '9') {
                        _a[_s] = '0';
                        break;
                    }
                }
                break;
            } else if (_a[_s] != '9') {
                _g = _s + 1;
                break;
            }
        }
        _a[_s] += 1;
    } else { // 剔除末尾零
        for (_s --; _s > 0; _s --) {
            if (_a[_s] == _DECIMAL_POINT) {
                _g = _s;
                break;
            } else if (_a[_s] != '0') {
                _g = _s + 1;
                break;
            }
        }
    }
    _atom_set_extra_used(_string, _g);
}

#define _FLOAT_EXPONENT_BITS_32 8
#define _FLOAT_EXPONENT_MASK_32 0xff
#define _FLOAT_MANTISSA_BITS_32 23
#define _FLOAT_MANTISSA_MASK_32 0x7fffff
#define _FLOAT_MANTISSA_MEOW_32 (_FLOAT_MANTISSA_MASK_32 <<  5)
#define _FLOAT_MANTISSA_1_32 0x400000
#define _FLOAT_BIAS_32 127
#define _FLOAT_PRECISION_32 7 /* lg(1 << 23) */

#define _FLOAT_EXPONENT_BITS_64 11
#define _FLOAT_EXPONENT_MASK_64 0x7ff
#define _FLOAT_MANTISSA_BITS_64 52
#define _FLOAT_MANTISSA_MASK_64 0xfffffffffffffL
#define _FLOAT_MANTISSA_MEOW_64 (_FLOAT_MANTISSA_MASK_64 << 6)
#define _FLOAT_MANTISSA_1_64 0x8000000000000L
#define _FLOAT_BIAS_64 1023
#define _FLOAT_PRECISION_64 16 /* lg(1 << 52) */

static void _cache_push_number_float32(
        page * _thread, atom * _string, uint32_t _input) {
    // 标准拆分，一个浮点数由正负号，阶数，尾数组成
    int32_t _sign = _input >> (_FLOAT_EXPONENT_BITS_32 + _FLOAT_MANTISSA_BITS_32);
    int32_t _exponent = (_input >> _FLOAT_MANTISSA_BITS_32) & _FLOAT_EXPONENT_MASK_32;
    uint32_t _mantissa = _input & _FLOAT_MANTISSA_MASK_32;

    if (_exponent == _FLOAT_EXPONENT_MASK_32) {
        if (_mantissa) { // 非数
            // printf("%ld\n", _mantissa);
            if ((_mantissa & _FLOAT_MANTISSA_1_32) == 0) // 信号异常
                _cache_push_uint8(_thread, _string, '-');
            _cache_push_multi(_thread, _string, 0, 3, "nan");
        } else { // 无穷
            if (_sign)
                _cache_push_uint8(_thread, _string, '-');
            _cache_push_multi(_thread, _string, 0, 3, "inf");
        }
        return;
    } else if (_exponent) { // 普通浮点数
        /* 普通浮点数的尾数需要视做小数并在前面加一
        其真实值为 1 + (_mantissa / (1 << _FLOAT_MANTISSA_BITS_32))
        将其乘以 (1 << _FLOAT_MANTISSA_BITS_32)
        会得到 _mantissa | (1 << _FLOAT_MANTISSA_BITS_32)
        普通浮点数的阶数是 2 ^ (_exponent - _FLOAT_BIAS_32)
        由于前面的尾数乘了一个数，阶数这边需要除以它，刚好除的数也是二为底
        所以有下面的计算 */
        _exponent -= _FLOAT_BIAS_32 + _FLOAT_MANTISSA_BITS_32;
        _mantissa |= 1 << _FLOAT_MANTISSA_BITS_32;
    } else { // _exponent == 0
        if (_mantissa) {
            // 这里与普通浮点数不同，尾数不需要加一，而原始阶数视做 1
            _exponent = 1 - _FLOAT_BIAS_32 - _FLOAT_MANTISSA_BITS_32;
        } else { // 是零
            if (_sign)
                _cache_push_uint8(_thread, _string, '-');
            _cache_push_uint8(_thread, _string, '0');
            return;
        }
    }
    // printf("1-split %d %d %ld\n", _sign, _exponent, _mantissa);
    /* 此时公式是 (-1)^_sign * 2^_exponent * _mantissa
    可以进行真值计算，每次计算会近似，保证有效数字是 23 位以上 */
    int32_t _offset = 0;
    if (_exponent > 0) {
        for (int32_t _i = 0; _i < _exponent; _i ++) {
            _mantissa <<= 1;
            if (_mantissa > _FLOAT_MANTISSA_MEOW_32) {
                _mantissa /= 10;
                // 不是所有编译器都支持 128 位，所以这里不用魔数了
                // _mantissa = (_mantissa * 0xcccccccd) >> 35;
                _offset += 1;
            }
        }
    } else if (_exponent < 0) {
        _exponent = -_exponent;
        while (_mantissa < _FLOAT_MANTISSA_MEOW_32) {
            _mantissa = (_mantissa << 3) + (_mantissa << 1);
            _offset -= 1;
        }
        for (int32_t _i = 0; _i < _exponent; _i ++) {
            _mantissa >>= 1;
            if (_mantissa < _FLOAT_MANTISSA_MEOW_32) {
                _mantissa = (_mantissa << 3) + (_mantissa << 1);
                _offset -= 1;
            }
        }
    }
    int32_t _meow = 19; // 测试现在的 _mantissa 位数
    for (; _meow > 0; _meow --) {
        if (_mantissa > _cache_to_number_meow[_meow]) {
            break;
        }
    }
    _exponent = _offset + _meow;

    if (_sign)
        _cache_push_uint8(_thread, _string, '-');
    // printf("2-meow %d %d %d %d %ld\n", _sign, _exponent, _offset, _meow, _mantissa);
    // 标准输出会将小于 -4 和大于精度位数的值以科学计数法输出
    if (_exponent < -4 || _exponent > _FLOAT_PRECISION_32) {
        for (int32_t _i = _meow, _j = _meow - _FLOAT_PRECISION_32;
                _i >= _j; _i --) {
            uint32_t _m = _cache_to_number_meow[_i];
            char _p = '0';
            while (_mantissa >= _m) {
                _mantissa -= _m;
                _p += 1;
            }
            _cache_push_uint8(_thread, _string, _p);
            if (_i == _meow) {
                _cache_push_uint8(_thread, _string, _DECIMAL_POINT);
            }
        }
        _cache_push_number_round(_thread, _string);
        _cache_push_uint8(_thread, _string, 'e');
        if (_exponent > 0) {
            _cache_push_uint8(_thread, _string, '+');
        } else {
            _cache_push_uint8(_thread, _string, '-');
            _exponent = -_exponent;
        }
        for (_meow = 5; _meow > 0; _meow --) {
            if (_exponent > _cache_to_number_meow[_meow]) {
                break;
            }
        }
        if (_meow == 0) _meow = 1;
        for (int32_t _i = _meow; _i > 0; _i --) {
            uint32_t _m = _cache_to_number_meow[_i];
            char _p = '0';
            while (_exponent >= _m) {
                _exponent -= _m;
                _p += 1;
            }
            _cache_push_uint8(_thread, _string, _p);
        }
        _cache_push_uint8(_thread, _string, _exponent + '0');                        \
    } else {
        if (_exponent < 0) {
            _cache_push_uint8(_thread, _string, '0');
            _cache_push_uint8(_thread, _string, _DECIMAL_POINT);
            for (_exponent += 1; _exponent < 0; _exponent ++)
                _cache_push_uint8(_thread, _string, '0');
            for (int32_t _i = _meow, _j = _meow - _FLOAT_PRECISION_32;
                    _i >= _j; _i --) {
                uint32_t _m = _cache_to_number_meow[_i];
                char _p = '0';
                while (_mantissa >= _m) {
                    _mantissa -= _m;
                    _p += 1;
                }
                _cache_push_uint8(_thread, _string, _p);
            }
        } else {
            // for (int _i = _meow; _i > 0; _i --) {
            for (int32_t _i = _meow, _j = _meow - _FLOAT_PRECISION_32;
                    _i >= _j; _i --) {
                uint32_t _m = _cache_to_number_meow[_i];
                char _p = '0';
                while (_mantissa >= _m) {
                    _mantissa -= _m;
                    _p += 1;
                }
                _exponent -= 1;
                if (_exponent == -2)
                    _cache_push_uint8(_thread, _string, _DECIMAL_POINT);
                _cache_push_uint8(_thread, _string, _p);
            }
        }
        _cache_push_number_round(_thread, _string);
    }
}

static void _cache_push_number_float64(
        page * _thread, atom * _string, uint64_t _input) {
    int32_t _sign = _input >> (_FLOAT_EXPONENT_BITS_64 + _FLOAT_MANTISSA_BITS_64);
    int32_t _exponent = (_input >> _FLOAT_MANTISSA_BITS_64) & _FLOAT_EXPONENT_MASK_64;
    uint64_t _mantissa = _input & _FLOAT_MANTISSA_MASK_64;

    if (_exponent == _FLOAT_EXPONENT_MASK_64) {
        if (_mantissa) { // 非数
            if ((_mantissa & _FLOAT_MANTISSA_1_64) == 0) // 信号异常
                _cache_push_uint8(_thread, _string, '-');
            _cache_push_multi(_thread, _string, 0, 3, "nan");
        } else { // 无穷
            if (_sign)
                _cache_push_uint8(_thread, _string, '-');
            _cache_push_multi(_thread, _string, 0, 3, "inf");
        }
        return;
    } else if (_exponent) { // 普通浮点数
        _exponent -= _FLOAT_BIAS_64 + _FLOAT_MANTISSA_BITS_64;
        _mantissa |= 1L << _FLOAT_MANTISSA_BITS_64;
    } else { // _exponent == 0
        if (_mantissa) {
            _exponent = 1 - _FLOAT_BIAS_64 - _FLOAT_MANTISSA_BITS_64;
        } else { // 是零
            if (_sign)
                _cache_push_uint8(_thread, _string, '-');
            _cache_push_uint8(_thread, _string, '0');
            return;
        }
    }

    int32_t _offset = 0;
    if (_exponent > 0) {
        for (int32_t _i = 0; _i < _exponent; _i ++) {
            _mantissa <<= 1;
            if (_mantissa > _FLOAT_MANTISSA_MEOW_64) {
                _mantissa /= 10;
                _offset += 1;
            }
        }
    } else if (_exponent < 0) {
        _exponent = -_exponent;
        while (_mantissa < _FLOAT_MANTISSA_MEOW_64) {
            _mantissa = (_mantissa << 3) + (_mantissa << 1);
            _offset -= 1;
        }
        for (int32_t _i = 0; _i < _exponent; _i ++) {
            _mantissa >>= 1;
            if (_mantissa < _FLOAT_MANTISSA_MEOW_64) {
                _mantissa = (_mantissa << 3) + (_mantissa << 1);
                _offset -= 1;
            }
        }
    }
    int32_t _meow = 19; // 测试现在的 _mantissa 位数
    for (; _meow > 0; _meow --) {
        if (_mantissa > _cache_to_number_meow[_meow]) {
            break;
        }
    }
    _exponent = _offset + _meow;

    if (_sign)
        _cache_push_uint8(_thread, _string, '-');

    if (_exponent < -4 || _exponent > _FLOAT_PRECISION_64) {
        for (int32_t _i = _meow, _j = _meow - _FLOAT_PRECISION_64;
                _i >= _j; _i --) {
            uint64_t _m = _cache_to_number_meow[_i];
            char _p = '0';
            while (_mantissa >= _m) {
                _mantissa -= _m;
                _p += 1;
            }
            _cache_push_uint8(_thread, _string, _p);
            if (_i == _meow) {
                _cache_push_uint8(_thread, _string, _DECIMAL_POINT);
            }
        }
        _cache_push_number_round(_thread, _string);
        _cache_push_uint8(_thread, _string, 'e');
        if (_exponent > 0) {
            _cache_push_uint8(_thread, _string, '+');
        } else {
            _cache_push_uint8(_thread, _string, '-');
            _exponent = -_exponent;
        }
        for (_meow = 5; _meow > 0; _meow --) {
            if (_exponent > _cache_to_number_meow[_meow]) {
                break;
            }
        }
        if (_meow == 0) _meow = 1;
        for (int32_t _i = _meow; _i > 0; _i --) {
            uint64_t _m = _cache_to_number_meow[_i];
            char _p = '0';
            while (_exponent >= _m) {
                _exponent -= _m;
                _p += 1;
            }
            _cache_push_uint8(_thread, _string, _p);
        }
        _cache_push_uint8(_thread, _string, _exponent + '0');                        \
    } else {
        if (_exponent < 0) {
            _cache_push_uint8(_thread, _string, '0');
            _cache_push_uint8(_thread, _string, _DECIMAL_POINT);
            for (_exponent += 1; _exponent < 0; _exponent ++)
                _cache_push_uint8(_thread, _string, '0');
            for (int32_t _i = _meow, _j = _meow - _FLOAT_PRECISION_64;
                    _i >= _j; _i --) {
                uint64_t _m = _cache_to_number_meow[_i];
                char _p = '0';
                while (_mantissa >= _m) {
                    _mantissa -= _m;
                    _p += 1;
                }
                _cache_push_uint8(_thread, _string, _p);
            }
        } else {
            for (int32_t _i = _meow, _j = _meow - _FLOAT_PRECISION_64;
                    _i >= _j; _i --) {
                uint64_t _m = _cache_to_number_meow[_i];
                char _p = '0';
                while (_mantissa >= _m) {
                    _mantissa -= _m;
                    _p += 1;
                }
                _exponent -= 1;
                if (_exponent == -2)
                    _cache_push_uint8(_thread, _string, _DECIMAL_POINT);
                _cache_push_uint8(_thread, _string, _p);
            }
        }
        _cache_push_number_round(_thread, _string);
    }
}

static inline atom * _keyword_dot(atom * _keywords) {
    for (;;) {
        _keywords = _atom_get_keyword_next(_keywords);
        if (_keywords == 0) return 0;
        if (_atom_get_extra_used(_keywords) == 1) {
            char * _keep = _atom_get_extra_address(_keywords);
            if (_keep[0] == _DECIMAL_POINT) {
                return _keywords;
            }
        }
    }
}

// 特殊，扫描数字时屏蔽小数点符号
static void _atom_to_string_wrap_number(
        page * _thread, atom * _keywords, atom * _scan,
        atom * _string, char * _data, size_t _length) {
    if (_thread->_page_main->_uniform_dot) {
        char * _keep = _atom_get_extra_address(
            _thread->_page_main->_uniform_dot);
        _keep[0] = 'z';
        _ATOM_TO_STRING_WRAP(_data, _length);
        _keep[0] = _DECIMAL_POINT;
    } else {
        _ATOM_TO_STRING_WRAP(_data, _length);
    }
}

static atom * _atom_to_string_half(page * _thread, atom * _keywords,
        atom * _scan, atom * _string, atom * _atom) {
    if (_atom_get_type(_atom) == _TYPE_BASE) {
        _CODE_TO_STRING_DEFAULT(_KEYWORD_BASE);
        return _text_build_auto(_thread, _scan, _string);
    }

    _CODE_TO_STRING_DEFAULT(_KEYWORD_EXECUTE_L);
    _CODE_TO_STRING_DEFAULT(_KEYWORD_INTERPRET);

    switch(_atom_get_type(_atom)) {
        // num32 num64-64
        case _TYPE_BIT:
            _ATOM_TO_STRING_WRAP("bool", 4);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            if (_atom_get_int8(_atom)) {
                _ATOM_TO_STRING_WRAP("true", 4);
            } else {
                _ATOM_TO_STRING_WRAP("false", 5);
            }
            break;
        case _TYPE_CHAR:
            _ATOM_TO_STRING_WRAP("int8", 4);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_int8(
                _thread, _scan_extra(_scan), _atom_get_int8(_atom));
            break;
        case _TYPE_SHORT:
            _ATOM_TO_STRING_WRAP("int16", 5);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_int16(
                _thread, _scan_extra(_scan), _atom_get_int16(_atom));
            break;
        case _TYPE_INTEGER:
            _ATOM_TO_STRING_WRAP("int32", 5);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_int32(
                _thread, _scan_extra(_scan), _atom_get_int32(_atom));
            break;
        case _TYPE_LONG_64:
            _ATOM_TO_STRING_WRAP("int64", 5);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_int64(
                _thread, _scan_extra(_scan), _atom_get_int64(_atom));
            break;
        case _TYPE_UNSIGNED_CHAR:
            _ATOM_TO_STRING_WRAP("uint8", 5);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_uint8(
                _thread, _scan_extra(_scan), _atom_get_uint8(_atom));
            break;
        case _TYPE_UNSIGNED_SHORT:
            _ATOM_TO_STRING_WRAP("uint16", 6);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_uint16(
                _thread, _scan_extra(_scan), _atom_get_uint16(_atom));
            break;
        case _TYPE_UNSIGNED_INTEGER:
            _ATOM_TO_STRING_WRAP("uint32", 6);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_uint32(
                _thread, _scan_extra(_scan), _atom_get_uint32(_atom));
            break;
        case _TYPE_UNSIGNED_LONG_64:
            _ATOM_TO_STRING_WRAP("uint64", 6);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_uint64(
                _thread, _scan_extra(_scan), _atom_get_uint64(_atom));
            break;
        case _TYPE_FLOAT:
            _ATOM_TO_STRING_WRAP("float32", 7);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_float32(
                _thread, _scan_extra(_scan), _atom_get_uint32(_atom));
            break;
        case _TYPE_DOUBLE_64:
            _ATOM_TO_STRING_WRAP("float64", 7);
            _CODE_TO_STRING_DEFAULT(_KEYWORD_SEPARATOR);
            _cache_push_number_float64(
                _thread, _scan_extra(_scan), _atom_get_uint64(_atom));
            break;
    }

    _atom_to_string_wrap_number(_thread, _keywords, _scan, _string,
        _atom_get_extra_address(_scan_extra(_scan)),
        _atom_get_extra_used(_scan_extra(_scan)));
    _cache_clear(_scan_extra(_scan));

    _CODE_TO_STRING_DEFAULT(_KEYWORD_EXECUTE_R);
    return _text_build_auto(_thread, _scan, _string);
}

#endif

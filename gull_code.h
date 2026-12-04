#ifndef _GULL_CODE_H
#define _GULL_CODE_H 1

#include "gull_page.h"
#include "gull_text.h"
#include "gull_keyword.h"

static inline size_t _code_check(atom * _atom) {
    return _atom_get_type(_atom) >= _TYPE_LINE &&
        _atom_get_type(_atom) <= _TYPE_ACCESS;
}

/* 在没有指定的情况下，所有的 first 都指向自己 */
static inline atom * _code_allocate(page * _thread, size_t _type) {
    atom * _atom = _page_allocate_double(_thread);
    _atom_set_info(_atom, _TYPE_INFO_FULL);
    _atom_set_reference(_atom, 1); /* 立即使用 */
    _atom_set_type(_atom, _type);
    return _atom;
}

/* line 需要初始化 */
static inline atom * _code_line(page * _thread) {
    atom * _atom = _code_allocate(_thread, _TYPE_LINE);
    _atom_set_code_first(_atom, _atom);
    _atom_set_code_previous(_atom, 0);
    _atom_set_code_current(_atom, 0);
    _atom_set_code_next(_atom, 0);
    return _atom;
}

/* 需要继承 first 的模块 */
static inline atom * _code_inherit(
        page * _thread, size_t _type, atom * _previous) {
    atom * _atom = _page_allocate_double(_thread);
    _atom_set_info(_atom, _TYPE_INFO_FULL);
    _atom_set_reference(_atom, 1); /* 立即使用 */
    _atom_set_type(_atom, _type);
    _atom_set_code_first(_atom, _atom_get_code_first(_previous));
    _atom_set_code_previous(_atom, _previous);
    return _atom;
}

static void _code_next(page * _thread) {
    /* 如果后续链表没有使用，就阻止游标移动，继续使用当前链表 */
    if (_atom_get_code_next(_thread->_scan_cursor) == 0) return;
    atom * _link = _code_inherit(
        _thread, _atom_allow_code_access(_thread->_scan_cursor) ?
        _TYPE_ACCESS : _TYPE_TAIL, _thread->_scan_cursor);
    _atom_set_code_current(_link, _atom_get_code_next(_thread->_scan_cursor));
    _atom_set_code_next(_link, 0);
    if (_atom_get_code_next(_thread->_scan_cursor) &&
            _code_check(_atom_get_code_next(_thread->_scan_cursor))) {
        _atom_set_code_previous(_atom_get_code_next(_thread->_scan_cursor), _link);
    }
    _atom_set_code_next(_thread->_scan_cursor, _link);
    _thread->_scan_cursor = _link;
}

/* 下移分支链表 */
static void _code_down(page * _thread, size_t _type) {
    /* 这里保证 code_next 一定是空的 */
    _code_next(_thread);
    atom * _link = _code_allocate(_thread, _type);
    _atom_set_code_first(_link, _link);
    _atom_set_code_previous(_link, _thread->_scan_cursor);
    _atom_set_code_current(_link, 0);
    _atom_set_code_next(_link, 0);

    if (_atom_get_code_current(_thread->_scan_cursor)) {
        _atom_set_code_next(_thread->_scan_cursor, _link);
    } else {
        _atom_set_code_current(_thread->_scan_cursor, _link);
    }
    _thread->_scan_cursor = _link;
}

static void _code_down_twice(
        page * _thread, size_t _type, size_t _twice) {
    if (_twice) { /* 二次分支链表 */
        _code_next(_thread);
        /* 后续会转为 _TYPE_SEQUENCE */
        atom * _quick = _code_allocate(_thread, _TYPE_QUICK);
        atom * _link = _code_allocate(_thread, _type);
        _atom_set_code_first(_quick, _quick);
        _atom_set_code_previous(_quick, _thread->_scan_cursor);
        _atom_set_code_current(_quick, _link);
        _atom_set_code_next(_quick, 0);
        _atom_set_code_first(_link, _link);
        _atom_set_code_previous(_link, _quick);
        _atom_set_code_current(_link, 0);
        _atom_set_code_next(_link, 0);

        if (_atom_get_code_current(_thread->_scan_cursor)) {
            _atom_set_code_next(_thread->_scan_cursor, _quick);
        } else {
            _atom_set_code_current(_thread->_scan_cursor, _quick);
        }
        _thread->_scan_cursor = _link;
    } else {
        _code_down(_thread, _type);
    }
}

/* 一个 code 只会包含 code text base 三种原子，base 原子无需删除 */
static inline void _code_release_direct(page * _thread, atom * _code) {
    #if (defined(__LP64__) && __LP64__) || (defined(_LP64) && _LP64)
        if (_atom_get_info(_code) == _TYPE_INFO_BRIEF_64) {
            _page_release_single(_thread, _code);
        } else
    #endif
    if (_atom_get_info(_code) == _TYPE_INFO_FULL) {
        #if !((defined(__LP64__) && __LP64__) || (defined(_LP64) && _LP64))
            if (_atom_get_type(_code) == _TYPE_BRIEF_32) {
                _page_release_double(_thread, _code);
            } else
        #endif
        if (_atom_get_type(_code) == _TYPE_TEXT) {
            _page_release_extra(_thread, _code);
            _page_release_double(_thread, _code);
        } else if (_code_check(_code)) {
            if (_atom_get_code_next(_code))
                _code_release_direct(_thread, _atom_get_code_next(_code));
            if (_atom_get_code_current(_code))
                _code_release_direct(_thread, _atom_get_code_current(_code));
        }
    }
    /* 这里仅做简易回收，删除时不考虑引用数量，正式回收需要按引用数量进行 */
}

static inline void _code_clear_line(page * _thread) {
    while (_atom_get_type(_thread->_scan_cursor) != _TYPE_LINE) {
        _thread->_scan_cursor = _atom_get_code_first(_thread->_scan_cursor);
        if (_atom_allow_code_up(_thread->_scan_cursor)) {
            _thread->_scan_cursor = _atom_get_code_previous(_thread->_scan_cursor);
        }
    }
    if (_atom_get_code_current(_thread->_scan_cursor)) {
        _code_release_direct(_thread, _atom_get_code_current(_thread->_scan_cursor));
        _atom_set_code_current(_thread->_scan_cursor, 0);
    }
    if (_atom_get_code_next(_thread->_scan_cursor)) {
        _code_release_direct(_thread, _atom_get_code_next(_thread->_scan_cursor));
        _atom_set_code_next(_thread->_scan_cursor, 0);
    }
}

/* 自动越过多余结构 */
static void _code_auto(page * _thread) {
    for (atom * _temp; ; ) {
        _temp = _atom_get_code_first(_thread->_scan_cursor);
        if (_atom_allow_code_quick(_temp)) { /* 单独分支的链表 */
            _temp = _atom_get_code_previous(_temp);
            if (_atom_get_type(_temp) == _TYPE_QUICK) {
                _atom_set_type(_temp, _TYPE_SEQUENCE);
                _temp = _atom_get_code_previous(_temp);
            }
            _thread->_scan_cursor = _temp;
        } else {
            break;
        }
    }
}

/* 上移返回主链表 */
static size_t _code_up(page * _thread) {
    atom * _temp = _atom_get_code_first(_thread->_scan_cursor);
    if (_atom_get_code_previous(_temp) && _atom_allow_code_up(_temp)) {
        _thread->_scan_cursor = _atom_get_code_previous(_temp);
        _code_auto(_thread);
        return 0;
    }
    return 1; /* 已经抵达顶层，无法上移 */
}

#define _code_read_first() {                                                 \
    _type = _keyword_analyze(_thread);                                       \
    _cache = _type == _KEYWORD_TEXT ? _temp : _analyze;                      \
}

#define _code_read_one _cache_clear(_cache); _code_read_first

#define _code_concat(cache) _cache_push_multi(_thread, cache, 0,             \
    _atom_get_extra_address(_cache), _atom_get_extra_used(_cache))

static inline void _code_analyze_prepare(page * _thread) {
    _thread->_scan_keep = _code_line(_thread);
    _thread->_scan_cursor = _thread->_scan_keep;
}

/* 此函数会影响到 _scan_text _scan_unicode _scan_byte _scan_file */
/* 以及 _scan_analyze _scan_temp */
/* _scan_assist _scan_words _scan_level _scan_max _scan_piece */
/* 扫描结果会放入 _scan_keep 和 _scan_cursor 内 */
static void _code_analyze(page * _thread) {

    size_t _type;
    atom * _cache;

    atom * _analyze = _thread->_scan_analyze;
    atom * _temp = _thread->_scan_temp;
    atom * _assist = _thread->_scan_assist;
    atom * _words = _thread->_scan_words;

    for (; ; ) {
        _code_read_first();
        _start:
        // printf("start assist_used:%zu level:%zu max:%zu piece:%zu\n",
        //     _atom_get_extra_used(_assist), *_level, *_max, *_piece);
        if (_atom_get_extra_used(_assist)) {
            for (; ; ) {
                if (_type == _KEYWORD_EOF) {
                    return;
                } else if (_type == _KEYWORD_ASSIST) {
                    /* 辅助中出现辅助标记表示取消 */
                    _cache_clear(_assist);
                    _code_clear_line(_thread);
                    _code_read_one();
                    break;
                } else if (_type == _KEYWORD_SEPARATOR) {
                    /* 保留任何隔离符号 */
                    _code_concat(_assist);
                    _code_read_one();
                } else {
                    /* 结束并转到普通模式，并将转译字符转为真实字符 */
                    _code_down(_thread, _TYPE_COMMENT);
                    _atom_set_code_next(_thread->_scan_cursor, _text_build(
                        _thread, _atom_get_extra_address(_assist) + 1,
                        _atom_get_extra_used(_assist) - 1, 1));
                    _thread->_scan_cursor = _atom_get_code_previous(_thread->_scan_cursor);
                    _cache_clear(_assist);
                    break;
                }
            }
        } else if (_thread->_scan_level) {
            size_t _count = (_thread->_scan_piece == 1 || _thread->_scan_piece == 2) ? -1 : 0;
            for (size_t _keep = _atom_get_extra_used(_words);;) {
                if (_type == _KEYWORD_EOF) {
                    return;
                } else if (_type == _KEYWORD_SEPARATOR) {
                    _thread->_scan_piece += 2;
                    // printf("read type %zu %zu\n", _type, *_piece);
                    if (_count != -1 && _count > _thread->_scan_max) _thread->_scan_max = _count;
                    _count = 0;
                    _keep = _atom_get_extra_used(_words);
                    _code_concat(_words);
                } else if (_type == _KEYWORD_WORD && _count != -1) {
                    _thread->_scan_piece += 2;
                    // printf("read type %zu %zu\n", _type, *_piece);
                    _count += 1;
                    _code_concat(_words);
                    if (_count == _thread->_scan_level) {
                        _code_next(_thread);
                        // printf("piece:%zu level:%zu max:%zu keep:%zu\n",
                        //     *_piece, *_level, *_max, _keep);
                        if (_atom_get_code_current(_thread->_scan_cursor)) {
                            _atom_set_code_next(_thread->_scan_cursor, _text_build(
                                _thread, _atom_get_extra_address(_words),
                                _keep, _thread->_scan_piece / 2 > _thread->_scan_level + 1 ?
                                _thread->_scan_max + 1 : _thread->_scan_piece & 1 ? 0 : 1));
                        } else {
                            _atom_set_code_current(_thread->_scan_cursor, _text_build(
                                _thread, _atom_get_extra_address(_words),
                                _keep, _thread->_scan_piece / 2 > _thread->_scan_level + 1 ?
                                _thread->_scan_max + 1 : _thread->_scan_piece & 1 ? 0 : 1));
                        }
                        _thread->_scan_level = 0;
                        _thread->_scan_max = 0;
                        _thread->_scan_piece = 0;
                        _cache_clear(_words);
                        _code_auto(_thread);
                        _code_read_one();
                        break;
                    }
                } else {
                    if (_type == _KEYWORD_TEXT) {
                        // printf("read text %zu %s\n",
                        //     _cache->text_length, _cache->extra_address);
                        _thread->_scan_piece |= 1;
                    } else {
                        _thread->_scan_piece += 2;
                    }
                    // printf("read type %zu %zu\n", _type, *_piece);
                    if (_count != -1 && _count > _thread->_scan_max) _thread->_scan_max = _count;
                    _count = -1;
                    _code_concat(_words);
                }
                _code_read_one();
            }
        }

        for (; ; ) {
            switch (_type) {
                case _KEYWORD_TEXT:
                    _code_next(_thread);
                    if (_atom_get_code_current(_thread->_scan_cursor)) {
                        _atom_set_code_next(_thread->_scan_cursor, _text_build(
                            _thread, _atom_get_extra_address(_cache),
                            _atom_get_extra_used(_cache), 0));
                    } else {
                        _atom_set_code_current(_thread->_scan_cursor, _text_build(
                            _thread, _atom_get_extra_address(_cache),
                            _atom_get_extra_used(_cache), 0));
                    }
                    _code_auto(_thread);
                    break;
                case _KEYWORD_EXECUTE_L:
                    _code_down(_thread, _TYPE_EXECUTE);
                    break;
                case _KEYWORD_SEQUENCE_L:
                    _code_down(_thread, _TYPE_SEQUENCE);
                    break;
                case _KEYWORD_SYNCHRONIC_L:
                    _code_down(_thread, _TYPE_SYNCHRONIC);
                    break;
                case _KEYWORD_STATIC_L:
                    _code_down(_thread, _TYPE_STATIC);
                    break;
                case _KEYWORD_EXECUTE_R:
                case _KEYWORD_SEQUENCE_R:
                case _KEYWORD_SYNCHRONIC_R:
                case _KEYWORD_STATIC_R:
                    if (_atom_allow_code_access(_thread->_scan_cursor) || /* 提前结束错误 */
                            _code_up(_thread)) { /* 右关键词比左边多 */
                        return;
                    }
                    break;
                case _KEYWORD_EXTEND:
                    _code_down_twice(_thread, _TYPE_EXTEND,
                        _atom_allow_code_access(_thread->_scan_cursor));
                        break;
                case _KEYWORD_MARK:
                    _code_down_twice(_thread, _TYPE_MARK,
                        _atom_allow_code_access(_thread->_scan_cursor));
                        break;
                case _KEYWORD_JUMP:
                    _code_down_twice(_thread, _TYPE_JUMP,
                        _atom_allow_code_access(_thread->_scan_cursor));
                        break;
                case _KEYWORD_EXPLAIN:
                    if (_atom_get_type(_thread->_scan_cursor) == _TYPE_EXTEND) {
                        _atom_set_type(_thread->_scan_cursor, _TYPE_EXTEND_EXPLAIN);
                    } else {
                        _code_down_twice(_thread, _TYPE_EXPLAIN,
                            _atom_allow_code_access(_thread->_scan_cursor));
                    }
                    break;
                case _KEYWORD_INTERPRET:
                    if (_atom_get_type(_thread->_scan_cursor) == _TYPE_EXTEND) {
                        _atom_set_type(_thread->_scan_cursor, _TYPE_EXTEND_INTERPRET);
                    } else {
                        _code_down_twice(_thread, _TYPE_INTERPRET,
                            _atom_allow_code_access(_thread->_scan_cursor));
                    }
                    break;
                case _KEYWORD_COMMENT:
                    /* 注释遇到非首位的情况 */
                    if (_atom_allow_code_access(_thread->_scan_cursor)) {
                        /* 连续注释视为同一个 */
                        if (_atom_get_type(_thread->_scan_cursor) != _TYPE_COMMENT) {
                            return;
                        }
                    } else {
                        _code_down(_thread, _TYPE_COMMENT);
                    }
                    break;
                case _KEYWORD_RETURN:
                    if (_atom_allow_code_access(_thread->_scan_cursor)) {
                        /* 连续返回视为返回空值 */
                        if (_atom_get_type(_thread->_scan_cursor) != _TYPE_RETURN) {
                            _code_auto(_thread);
                        } else {
                            return; /* 返回遇到非首位的情况，打断 */
                        }
                    } else {
                        _code_down(_thread, _TYPE_RETURN);
                    }
                    break;
                case _KEYWORD_BASE:
                    _code_next(_thread);
                    if (_atom_get_code_current(_thread->_scan_cursor)) {
                        _atom_set_code_next(_thread->_scan_cursor,
                            (atom *) _thread->_page_main->_uniform_base);
                    } else {
                        _atom_set_code_current(_thread->_scan_cursor,
                            (atom *) _thread->_page_main->_uniform_base);
                    }
                    size_t _r = _atom_get_reference(
                        (atom *) _thread->_page_main->_uniform_base);
                    _atom_set_reference(
                        (atom *) _thread->_page_main->_uniform_base, _r + 1);
                    _code_auto(_thread);
                    break;
                case _KEYWORD_CANCEL: /* 清理当前行 */
                    _code_clear_line(_thread);
                    break;
                case _KEYWORD_ACCESS:
                    /* 如果当前的游标是单独分支链表的头部，不允许增加连接 */
                    if (_atom_allow_code_access(_thread->_scan_cursor)) {
                        return;
                    } else if (_atom_get_code_next(_thread->_scan_cursor)) {
                        atom * _next = _atom_get_code_next(_thread->_scan_cursor);
                        if (_atom_allow_code_quick(_next)) {
                            if (_atom_get_type(_next) == _TYPE_COMMENT &&
                                    !_atom_get_code_current(_next)) {
                                /* 辅助转为注释 */
                                _atom_set_code_current(
                                    _next, _atom_get_code_next(_next));
                                _atom_set_code_next(_next, 0);
                            }
                            while (_atom_get_code_next(_next)) {
                                atom * _temp = _atom_get_code_next(_next);
                                if (_atom_get_type(_temp) == _TYPE_ACCESS) {
                                    _next = _temp;
                                } else {
                                    break;
                                }
                            }
                            _thread->_scan_cursor = _next;
                        } else {
                            atom * _phrase =
                                _code_allocate(_thread, _TYPE_PHRASE);
                            _atom_set_code_first(_phrase, _phrase);
                            _atom_set_code_previous(_phrase, _thread->_scan_cursor);
                            _atom_set_code_next(_thread->_scan_cursor, _phrase);
                            _atom_set_code_current(_phrase, _next);
                            if (_code_check(_next)) {
                                _atom_set_code_first(_next, _phrase);
                                _atom_set_code_previous(_next, _phrase);
                            }
                            _thread->_scan_cursor = _phrase;
                       }
                    } else if (_atom_get_code_current(_thread->_scan_cursor)) {
                        atom * _current = _atom_get_code_current(_thread->_scan_cursor);
                        if (_atom_allow_code_quick(_current)) {
                            while (_atom_get_code_next(_current)) {
                                atom * _temp = _atom_get_code_next(_current);
                                if (_atom_get_type(_temp) == _TYPE_ACCESS) {
                                    _current = _temp;
                                } else {
                                    break;
                                }
                            }
                            _thread->_scan_cursor = _current;
                        } else {
                            atom * _phrase =
                                _code_allocate(_thread, _TYPE_PHRASE);
                            _atom_set_code_first(_phrase, _phrase);
                            _atom_set_code_previous(_phrase, _thread->_scan_cursor);
                            _atom_set_code_current(_thread->_scan_cursor, _phrase);
                            _atom_set_code_current(_phrase, _current);
                            if (_code_check(_current)) {
                                _atom_set_code_first(_current, _phrase);
                                _atom_set_code_previous(_current, _phrase);
                            }
                            _thread->_scan_cursor = _phrase;
                        }
                    } else {
                        return;
                    }
                    break;
                case _KEYWORD_WORD:
                    _thread->_scan_level = 1;
                    _thread->_scan_max = 0;
                    for (; ; ) {
                        _code_read_one(); /* 读取下一个 */
                        // printf("read type first %zu\n", _type);
                        /* 分割符号表示开始记录 */
                        if (_type == _KEYWORD_SEPARATOR) {
                            _thread->_scan_piece = 0;
                        } else if (_type == _KEYWORD_WORD) {
                            _thread->_scan_level += 1;
                            continue;
                        } else {
                            if (_type == _KEYWORD_TEXT) {
                                _thread->_scan_piece = 1;
                            } else {
                                _thread->_scan_piece = 2;
                            }
                            _code_concat(_words);
                        }
                        _code_read_one();
                        goto _start;
                    }
                case _KEYWORD_ASSIST:
                    if (_atom_allow_code_access(_thread->_scan_cursor)) {
                        return;
                    } else {
                        _cache_push_uint8(_thread, _assist, _KEYWORD_ASSIST);
                        _code_read_one();
                        goto _start;
                    }
                    break;
                case _KEYWORD_EOF:
                    return;
            }
            _code_read_one();
        }
    }
}

#endif

#ifndef _GULL_LISP_H
#define _GULL_LISP_H 1

#include "gull_cache.h"
#include "gull_reference.h"

static inline atom * _lisp_allocate(page * _thread) {
    atom * _lisp = _page_allocate_double(_thread);
    _atom_set_info(_lisp, _TYPE_INFO_FULL);
    _atom_set_reference(_lisp, 0);
    _atom_set_type(_lisp, _TYPE_LISP);
    _atom_set_lisp_previous(_lisp, _lisp);
    _atom_set_s4(_lisp, 0);
    _atom_set_lisp_one(_lisp, 0);
    _atom_set_lisp_two(_lisp, 0);
    return _lisp;
}

static inline atom * _lisp_append(
        page * _thread, atom * _lisp, atom * _value) {
    atom * _last = _atom_get_lisp_previous(_lisp);
    if (_last == _lisp) {
        if (_atom_get_lisp_one(_last) == 0) {
            _atom_set_lisp_one(_last, _value);
            _reference_increase(_thread, _lisp, _value);
            return _value;
        }
        if (_atom_get_lisp_two(_last) == 0) {
            _atom_set_lisp_two(_last, _value);
            _reference_increase(_thread, _lisp, _value);
            return _value;
        }
    }

    atom * _tail = _page_allocate_double(_thread);
    _atom_set_info(_tail, _TYPE_INFO_FULL);
    _atom_set_reference(_tail, 0);
    _atom_set_type(_tail, _TYPE_TAIL);
    _atom_set_lisp_previous(_tail, _last);
    _atom_set_s4(_tail,
        _last == _lisp ? 3 : _atom_get_s4(_last) + 1);
    _atom_set_lisp_one(_tail, _atom_get_lisp_two(_last));
    _atom_set_lisp_two(_tail, _value);
    // 添加到链表的记录里
    _atom_set_lisp_previous(_lisp, _tail);
    // 修改链表原尾部的数据
    _atom_set_lisp_two(_last, _tail);

    _reference_increase(_thread, _lisp, _value);
    return _value;
}

#define _lisp_iter_1(_lisp, _keep, _cursor, _apply) { \
    atom * _keep = _lisp; \
    atom * _cursor = _atom_get_lisp_one(_keep); \
    if (_cursor) _apply; \
    _cursor = _atom_get_lisp_two(_keep); \
    if (_cursor) { \
        while (_atom_get_info(_cursor) == _TYPE_INFO_FULL && \
                _atom_get_type(_cursor) == _TYPE_TAIL) { \
            _keep = _cursor; \
            _cursor = _atom_get_lisp_one(_keep); \
            _apply; \
            _cursor = _atom_get_lisp_two(_keep); \
        } \
        _apply; \
    } \
}

#define _lisp_iter_r(_lisp, _keep, _cursor, _apply) { \
    atom * _keep = _atom_get_lisp_previous(_lisp); \
    atom * _cursor = _atom_get_lisp_two(_keep); \
    if (_cursor) _apply; \
    _cursor = _atom_get_lisp_one(_keep); \
    if (_cursor) _apply; \
    while (_keep != _lisp) { \
        _keep = _atom_get_lisp_previous(_keep); \
        _cursor = _atom_get_lisp_one(_keep); \
        _apply; \
    } \
}

static size_t _lisp_traversal(
        page * _thread, atom* _scan, atom * _container, atom * _target) {
    size_t _result = 0;
    //*
    _lisp_iter_r(_container, _keep, _one, {
        _result |= _reference_traversal(_thread, _scan, _one, _target);
    });
    /*/
    atom * _last = _atom_get_lisp_previous(_container);
    if (_atom_get_lisp_two(_last)) {
        _result |= _reference_traversal(
            _thread, _scan, _atom_get_lisp_two(_last), _target);
    }
    if (_atom_get_lisp_one(_last)) {
        _result |= _reference_traversal(
            _thread, _scan, _atom_get_lisp_one(_last), _target);
    }

    while (_last != _container) {
        _last = _atom_get_lisp_previous(_last);
        _result |= _reference_traversal(
            _thread, _scan, _atom_get_lisp_one(_last), _target);
    }
    //*/
    if (_result) return _atom_set_container_loop(_container, 1);
    else return 0;
}

static void _lisp_record(page * _thread, atom* _loop, atom * _container) {
    //*
    _cache_push(_thread, _atom_get_a6(_loop), atom *, _container);
    _lisp_iter_r(_container, _keep, _one, {
        _tree_set_insert_container(_thread, _loop, _one, 1);
    });
    /*/
    atom * _last = _atom_get_lisp_previous(_container);
    if (_atom_get_lisp_two(_last)) {
        _tree_set_insert_container(
                _thread, _loop, _atom_get_lisp_two(_last), 1);
    }
    if (_atom_get_lisp_one(_last)) {
        _tree_set_insert_container(
                _thread, _loop, _atom_get_lisp_one(_last), 1);
    }
    while (_last != _container) {
        _last = _atom_get_lisp_previous(_last);
        _tree_set_insert_container(
            _thread, _loop, _atom_get_lisp_one(_last), 1);
    }
    //*/
}

static void _lisp_release(page * _thread, atom * _atom, size_t _special) {
    if (_special == 0) {
        _lisp_iter_r(_atom, _keep, _one, {
            _reference_decrease(_thread, 0, _one);
        });
    }
    atom * _last = _atom_get_lisp_previous(_atom);
    atom * _keep = _atom_get_lisp_previous(_last);
    _page_release_double(_thread, _last);
    while(_last != _atom) {
        _last = _keep;
        _keep = _atom_get_lisp_previous(_last);
        _page_release_double(_thread, _last);
    }
}

static size_t _lisp_size(atom * _atom) {
    atom * _last = _atom_get_lisp_previous(_atom);
    if (_last == _atom) {
        if (_atom_get_lisp_one(_atom) == 0) return 0;
        if (_atom_get_lisp_two(_atom) == 0) return 1;
        return 2;
    } else {
        return _atom_get_s4(_last);
    }
}

// 移除成功返回 -1 (注意这里是无符号) 失败返回链表长度
static size_t _lisp_remove(page * _thread, atom * _lisp, size_t _index) {
    size_t _size = _lisp_size(_lisp);
    if (_index >= _size) return _size;

    atom * _target;
    if (_index == _size - 1) {
        if (_size == 1) { // 0 1
            _target = _atom_get_lisp_one(_lisp);
            _atom_set_lisp_one(_lisp, 0);
        } else if (_size == 2) { // 1 2
            _target = _atom_get_lisp_two(_lisp);
            _atom_set_lisp_two(_lisp, 0);
        } else { // 2+ 3+
            atom * _node = _atom_get_lisp_previous(_lisp);
            _target = _atom_get_lisp_two(_node);
            _atom_set_lisp_two(
                _atom_get_lisp_previous(_node),
                _atom_get_lisp_one(_node));
            _atom_set_lisp_previous(
                _lisp, _atom_get_lisp_previous(_node));
            _page_release_double(_thread, _node);
        }
    } else if (_index == _size - 2) {
        if (_size == 2) { // 0 2
            _target = _atom_get_lisp_one(_lisp);
            _atom_set_lisp_one(_lisp, _atom_get_lisp_two(_lisp));
            _atom_set_lisp_two(_lisp, 0);
        } else { // 1+ 3+
            atom * _node = _atom_get_lisp_previous(_lisp);
            _target = _atom_get_lisp_one(_node);
            _atom_set_lisp_two(
                _atom_get_lisp_previous(_node),
                _atom_get_lisp_two(_node));
            _atom_set_lisp_previous(
                _lisp, _atom_get_lisp_previous(_node));
            _page_release_double(_thread, _node);
        }
    } else if (_index == 0) { // 0 3+
        _target = _atom_get_lisp_one(_lisp);
        atom * _node = _atom_get_lisp_two(_lisp);
        _atom_set_lisp_one(_lisp, _atom_get_lisp_one(_node));
        _atom_set_lisp_two(_lisp, _atom_get_lisp_two(_node));
        if (_size == 3) { // 0 3
            _atom_set_lisp_previous(_lisp, _lisp);
        } else {
            _atom_set_lisp_previous(
                _atom_get_lisp_two(_node), _lisp);
        }
        _page_release_double(_thread, _node);
    } else {
        atom * _node = _lisp;
        for (size_t _i = 0; _i < _index; _i ++) {
            _node = _atom_get_lisp_two(_node);
        }
        _target = _atom_get_lisp_one(_node);
        _atom_set_lisp_two(
            _atom_get_lisp_previous(_node),
            _atom_get_lisp_two(_node));
        _atom_set_lisp_previous(
            _atom_get_lisp_two(_node),
            _atom_get_lisp_previous(_node));
        _page_release_double(_thread, _node);
    }

    if (_size > 3) {
        _atom_set_s4(_atom_get_lisp_previous(_lisp), _size - 1);
    }

    _reference_decrease(_thread, _lisp, _target);
    return -1;
}

// 移除成功返回 -1 (注意这里是无符号) 失败返回链表长度
static size_t _lisp_insert(page * _thread, atom * _lisp, atom * _value, size_t _index) {
    size_t _size = _lisp_size(_lisp);
    if (_index > _size) return _size;

    if (_index == _size) { // 0 0 | 1 1 | 2+ 2+
        _lisp_append(_thread, _lisp, _value);
        return -1;
    }

    if (_index == 0) {
        if (_size == 1) { // 0 1
            _atom_set_lisp_two(_lisp, _atom_get_lisp_one(_lisp));
            _atom_set_lisp_one(_lisp, _value);
        } else { // 0 2+
            atom * _tail = _page_allocate_double(_thread);
            _atom_set_info(_tail, _TYPE_INFO_FULL);
            _atom_set_reference(_tail, 0);
            _atom_set_type(_tail, _TYPE_TAIL);
            _atom_set_lisp_previous(_tail, _lisp); // 新节点作为第二个
            if (_size == 2) { // 0 2
                _atom_set_lisp_previous(_lisp, _tail);
            } else {
                _atom_set_lisp_previous(
                    _atom_get_lisp_two(_lisp), _tail);
            }
            _atom_set_lisp_one(_tail, _atom_get_lisp_one(_lisp));
            _atom_set_lisp_two(_tail, _atom_get_lisp_two(_lisp));
            _atom_set_lisp_one(_lisp, _value);
            _atom_set_lisp_two(_lisp, _tail);
        }
    } else {
        atom * _node = _lisp;
        for (size_t _i = 1; _i < _index; _i ++) {
            _node = _atom_get_lisp_two(_node);
        }
        atom * _tail = _page_allocate_double(_thread);
        _atom_set_info(_tail, _TYPE_INFO_FULL);
        _atom_set_reference(_tail, 0);
        _atom_set_type(_tail, _TYPE_TAIL);
        _atom_set_lisp_previous(_tail, _node);
        if (_index == _size - 1) { // 1+ 2+
            _atom_set_lisp_previous(_lisp, _tail);
        } else {
            _atom_set_lisp_previous(
                _atom_get_lisp_two(_node), _tail);
        }
        _atom_set_lisp_one(_tail, _value);
        _atom_set_lisp_two(_tail, _atom_get_lisp_two(_node));
        _atom_set_lisp_two(_node, _tail);
    }

    if (_size > 1) {
        _atom_set_s4(_atom_get_lisp_previous(_lisp), _size + 1);
    }

    _reference_increase(_thread, _lisp, _value);
}

static atom * _lisp_to_list(page * _thread, atom * _lisp, size_t _reverse) {
    size_t _size = _lisp_size(_lisp) * sizeof(atom *);

    atom * _list = _list_allocate(_thread, _size);
    atom ** _address = _atom_get_extra_address(_list);
    size_t _i = 0;
    if (_reverse) {
        _lisp_iter_1(_lisp, _keep, _one, {
            _address[_i] = _one;
            _atom_increase_reference(_one);
            _i += 1;
        });
    } else {
        _lisp_iter_r(_lisp, _keep, _one, {
            _address[_i] = _one;
            _atom_increase_reference(_one);
            _i += 1;
        });
    }
    _atom_set_extra_used(_list, _size);
    return _list;
}

static atom * _lisp_from_list(page * _thread, atom * _list, size_t _reverse) {
    atom * _lisp = _lisp_allocate(_thread);

    size_t _size = _atom_get_extra_used(_list) / sizeof(atom *);
    atom ** _address = _atom_get_extra_address_block(_thread, _list);

    if (_reverse) {
        for (size_t _i = _size - 1; _i >= 0; _i --) {
            _lisp_append(_thread, _lisp, _address[_i]);
        }
    } else {
        for (size_t _i = 0; _i < _size; _i ++) {
            _lisp_append(_thread, _lisp, _address[_i]);
        }
    }
    _atom_set_extra_address_unblock(_thread, _list);
    return _lisp;
}

#endif

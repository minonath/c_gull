#ifndef _GULL_LISP_TEST_H
#define _GULL_LISP_TEST_H 1

#include "gull_list.h"
#include "gull_lisp.h"

void _lisp_debug(size_t _i, atom * _lisp) {
    printf("%ld\n    ", _i);
    _lisp_iter_1(_lisp, _keep, _one, printf("%p ", _one));
    printf("\nr   ");
    _lisp_iter_r(_lisp, _keep, _one, printf("%p ", _one));
    printf("\n");
}

void _list_print_data(atom * _list) {
    atom ** _mew = _atom_get_extra_address(_list);
    for (size_t _i = 0, _j = _atom_get_extra_used(_list) / sizeof(atom *); _i < _j; _i ++) {
        printf("%p ", _mew[_i]);
    }
    printf("\n");
}

void gull_lisp_test() {
    page * _process = _page_allocate_process(_PAGE_SIZE_64K, 12);
    
    _process->_container_traversals[0] = _loop_cache_traversal;
    _process->_container_records[0] = _loop_cache_record;
    _process->_container_releases[0] = _loop_cache_release;
    _process->_container_traversals[1] = _list_traversal;
    _process->_container_records[1] = _list_record;
    _process->_container_releases[1] = _list_release;
    _process->_container_traversals[2] = _lisp_traversal;
    _process->_container_records[2] = _lisp_record;
    _process->_container_releases[2] = _lisp_release;
    printf("%ld\n", _process->_page_used);
    /*
    atom * _niff = _lisp_allocate(_process);
    atom * _h1 = _lisp_allocate(_process);
    atom * _h2 = _lisp_allocate(_process);
    atom * _h3 = _lisp_allocate(_process);
    atom * _h4 = _lisp_allocate(_process);
    _lisp_append(_process, _niff, _h1);
    _lisp_append(_process, _niff, _h2);
    _lisp_append(_process, _niff, _h3);
    _lisp_append(_process, _niff, _niff);
    _lisp_append(_process, _niff, _h4);

    // _loop_cache_print(_atom_get_container_cache(_niff));

    _lisp_iter_1(_niff, _keep, _one, {
        printf("%p\n", _one);
    });
    _lisp_iter_r(_niff, _keep, _one, {
        printf("%p\n", _one);
    });
    return;
    //*/
    #define TEST 200
    atom * _list[TEST] = {0};
    atom * _lisp[TEST] = {0};
    atom * _root = _list_allocate(_process, 0);

    for (int _i = 0; _i < TEST; _i ++) {
        _list[_i] = _list_allocate(_process, 0);
        _list_append(_process, _root, _list[_i]);
        _lisp[_i] = _lisp_allocate(_process);
        _list_append(_process, _root, _lisp[_i]);
    }

    struct timespec _aaaa, _bbbb;
    clock_gettime(CLOCK_REALTIME, &_aaaa);
    
    srand(time(0));
    for (int _i = 0; _i < TEST; _i += 1) {
        printf("%ld\nT>P", _i);
        for(int _j = 0; _j <= (rand() % 7); _j ++) {
            int _k = rand() % TEST;
            printf(" %ld", _k);
            _list_append(_process, _list[_i], _lisp[_k]);
        }
        printf("\nP>P");
        for(int _j = 0; _j <= (rand() % 7); _j ++) {
            int _k = rand() % TEST;
            printf(" %ld", _k);
            _lisp_append(_process, _lisp[_i], _lisp[_k]);
        }
        printf("\nP>T");
        for(int _j = 0; _j <= (rand() % 7); _j ++) {
            int _k = rand() % TEST;
            printf(" %ld", _k);
            _lisp_append(_process, _lisp[_i], _list[_k]);
        }
        printf("\n");
    }
    clock_gettime(CLOCK_REALTIME, &_bbbb);
    printf("time spend %ld %ld %ld %ld\n", _aaaa.tv_sec, _aaaa.tv_nsec, _bbbb.tv_sec, _bbbb.tv_nsec);
    printf("%ld\n", _process->_page_used);

    _list_release(_process, _root, 0);

    clock_gettime(CLOCK_REALTIME, &_bbbb);
    printf("time spend %ld %ld %ld %ld\n", _aaaa.tv_sec, _aaaa.tv_nsec, _bbbb.tv_sec, _bbbb.tv_nsec);
    printf("%ld\n", _process->_page_used);

    #define LLL 12
    atom * _test[LLL] = {};
    for (int _i = 0; _i < LLL; _i ++) {
        _test[_i] = _lisp_allocate(_process);
        _atom_increase_reference(_test[_i]);
    }

    for (int _i = 1; _i < LLL; _i ++) {
        size_t _k = rand() % _i;
        printf("___________ %ld\n", _k);
        _lisp_append(_process, _test[0], _test[_i]);
        _lisp_debug(_i, _test[0]);
        _lisp_remove(_process, _test[0], _k);
        _lisp_debug(_i, _test[0]);
        _lisp_insert(_process, _test[0], _test[_i], _k);
        _lisp_debug(_i, _test[0]);
        printf("___________\n");
    }

    atom * _l = _lisp_to_list(_process, _test[0], 1);
    _atom_increase_reference(_l);
    _list_print_data(_l);

    atom * _p = _lisp_from_list(_process, _l, 0);
    _atom_increase_reference(_p);
    _lisp_debug(0, _p);
    _reference_decrease(_process, 0, _p);
    _reference_decrease(_process, 0, _l);

    for (int _i = 0; _i < LLL; _i ++) {
        _reference_decrease(_process, 0, _test[_i]);
    }

    clock_gettime(CLOCK_REALTIME, &_bbbb);
    printf("time spend %ld %ld %ld %ld\n", _aaaa.tv_sec, _aaaa.tv_nsec, _bbbb.tv_sec, _bbbb.tv_nsec);
    printf("%ld\n", _process->_page_used);
}

#endif

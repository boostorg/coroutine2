
//          Copyright Oliver Kowalke 2014.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

#include <boost/assert.hpp>
#include <boost/test/unit_test.hpp>

#include <boost/coroutine2/coroutine.hpp>

namespace coro = boost::coroutines2;

// instantiate all members, also those that are not used in this file
template class boost::coroutines2::detail::pull_coroutine< int >;
template class boost::coroutines2::detail::pull_coroutine< int & >;
template class boost::coroutines2::detail::push_coroutine< int >;
template class boost::coroutines2::detail::push_coroutine< int & >;

int value1 = 0;
std::string value2 = "";
bool value3 = false;
double value4 = .0;
int * value5 = nullptr;
int& value6 = value1;
int& value7 = value1;
int value8 = 0;
int value9 = 0;

struct X
{
    X() { value1 = 7; }
    ~X() { value1 = 0; }

    X( X const&) = delete;
    X & operator=( X const&) = delete;
};

class copyable
{
public:
    bool    state;

    copyable() :
        state( false)
    {}

    copyable( int) :
        state( true)
    {}

    void operator()( coro::coroutine< int >::push_type &)
    { value3 = state; }
};

class moveable
{
public:
    bool    state;

    moveable() :
        state( false)
    {}

    moveable( int) :
        state( true)
    {}

    moveable( moveable const&) = delete;
    moveable & operator=( moveable const&) = delete;

    moveable( moveable && other) :
        state( false)
    { std::swap( state, other.state); }

    moveable & operator=( moveable && other)
    {
        if ( this != & other) {
            state = other.state;
            other.state = false;
        }
        return * this;
    }

    void operator()( coro::coroutine< int >::push_type &)
    { value3 = state; }
};

class movedata
{
public:
    int     i;

    movedata( int i_) :
        i( i_)
    {}

    movedata( movedata const&) = delete;
    movedata & operator=( movedata const&) = delete;

    movedata( movedata && other) :
        i( 0)
    { std::swap( i, other.i); }

    movedata & operator=( movedata && other)
    {
        if ( this != & other) {
            i = other.i;
            other.i = 0;
        }
        return * this;
    }
};

struct my_exception {};

// counts its objects, copying throws if requested
class throwing_copy
{
public:
    static int  count;
    bool        do_throw;

    throwing_copy( bool do_throw_) :
        do_throw( do_throw_)
    { ++count; }

    throwing_copy( throwing_copy const& other) :
        do_throw( other.do_throw)
    {
        if ( do_throw) throw my_exception();
        ++count;
    }

    throwing_copy & operator=( throwing_copy const&) = delete;

    ~throwing_copy()
    { --count; }
};

int throwing_copy::count = 0;

// counts its objects at addresses that do not satisfy the alignment
// (128 is the maximum supported by GCC 5)
struct alignas( 128) overaligned
{
    static int  misaligned;

    overaligned()
    { check(); }

    overaligned( overaligned const&)
    { check(); }

    void check()
    {
        // `volatile`: compiler must not take the alignment for granted
        void * volatile p = this;
        if ( 0 != reinterpret_cast< std::uintptr_t >( p) % 128) ++misaligned;
    }
};

int overaligned::misaligned = 0;

// can be copied, moving throws
struct throwing_move
{
    throwing_move() = default;

    throwing_move( throwing_move const&)
    {}

    throwing_move( throwing_move &&)
    { throw my_exception(); }
};

// counts the stacks in use
class counting_stack
{
private:
    coro::default_stack     salloc_;

public:
    static int  count;

    boost::context::stack_context allocate()
    {
        boost::context::stack_context sctx = salloc_.allocate();
        ++count;
        return sctx;
    }

    void deallocate( boost::context::stack_context & sctx)
    {
        --count;
        salloc_.deallocate( sctx);
    }
};

int counting_stack::count = 0;

// coroutine-function that can be copied and moved
class stateful_fn
{
public:
    std::string     state;

    stateful_fn( std::string const& state_) :
        state( state_)
    {}

    template< typename Coro >
    void operator()( Coro &)
    { value2 = state; }
};

// coroutine-function, copying it throws if the countdown reaches zero
class throwing_fn
{
private:
    int     *   countdown_;

public:
    throwing_fn( int * countdown) :
        countdown_( countdown)
    {}

    throwing_fn( throwing_fn const& other) :
        countdown_( other.countdown_)
    { if ( 0 == --( * countdown_) ) throw my_exception(); }

    template< typename Coro >
    void operator()( Coro &)
    {}
};

void f1( coro::coroutine< void >::push_type & c)
{
    while ( c)
        c();
}

void f2( coro::coroutine< void >::push_type &)
{ ++value1; }

void f3( coro::coroutine< void >::push_type & c)
{
    ++value1;
    c();
    ++value1;
}

void f4( coro::coroutine< int >::push_type & c)
{
    c( 3);
    c( 7);
}

void f5( coro::coroutine< std::string >::push_type & c)
{
    std::string res("abc");
    c( res);
    res = "xyz";
    c( res);
}

void f6( coro::coroutine< int >::pull_type & c)
{ value1 = c.get(); }

void f7( coro::coroutine< std::string >::pull_type & c)
{ value2 = c.get(); }

void f8( coro::coroutine< std::tuple< double, double > >::pull_type & c)
{
    double x = 0, y = 0;
    std::tie( x, y) = c.get();
    value4 = x + y;
    c();
    std::tie( x, y) = c.get();
    value4 = x + y;
}

void f9( coro::coroutine< int * >::pull_type & c)
{ value5 = c.get(); }

void f91( coro::coroutine< int const* >::pull_type & c)
{ value5 = const_cast< int * >( c.get() ); }

void f10( coro::coroutine< int & >::pull_type & c)
{
    int & i = c.get();
    value5 = const_cast< int * >( & i);
}

void f101( coro::coroutine< int const& >::pull_type & c)
{
    int const& i = c.get();
    value5 = const_cast< int * >( & i);
}

void f11( coro::coroutine< std::tuple< int, int > >::pull_type & c)
{
    std::tie( value8, value9) = c.get();
}

void f12( coro::coroutine< void >::pull_type & c)
{
    value1 = 7;
    X x_;
    c();
    c();
}

void f16( coro::coroutine< int >::push_type & c)
{
    c( 1);
    c( 2);
    c( 3);
    c( 4);
    c( 5);
}

void f17( coro::coroutine< int >::pull_type & c, std::vector< int > & vec)
{
    int x = c.get();
    while ( 5 > x)
    {
        vec.push_back( x);
        x = c().get();
    }
}

void f20( coro::coroutine< int >::push_type &)
{}

void f21( coro::coroutine< int >::pull_type & c)
{
    while ( c)
    {
        value1 = c.get();
        c();
    }
}

void f22( coro::coroutine< movedata >::pull_type & c)
{
    movedata mv( c.get() );
    value1 = mv.i;
}

void test_move()
{
    {
        coro::coroutine< int >::pull_type coro1( f20);
        coro::coroutine< int >::pull_type coro2( f16);
        BOOST_CHECK( ! coro1);
        BOOST_CHECK( coro2);
        BOOST_CHECK_EQUAL( 1, coro2.get() );
        coro2();
        BOOST_CHECK_EQUAL( 2, coro2.get() );
        coro1 = std::move( coro2);
        BOOST_CHECK( coro1);
        BOOST_CHECK( ! coro2);
        coro1();
        BOOST_CHECK_EQUAL( 3, coro1.get() );
        BOOST_CHECK( ! coro2);
    }

    {
        value3 = false;
        copyable cp( 3);
        BOOST_CHECK( cp.state);
        BOOST_CHECK( ! value3);
        coro::coroutine< int >::pull_type coro( cp);
        BOOST_CHECK( cp.state);
        BOOST_CHECK( value3);
    }

    {
        value3 = false;
        moveable mv( 7);
        BOOST_CHECK( mv.state);
        BOOST_CHECK( ! value3);
        coro::coroutine< int >::pull_type coro( std::move( mv) );
        BOOST_CHECK( ! mv.state);
        BOOST_CHECK( value3);
    }

    {
        value1 = 0;
        movedata mv( 7);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK_EQUAL( 7, mv.i);
        coro::coroutine< movedata >::push_type coro( f22);
        coro( std::move( mv) );
        BOOST_CHECK_EQUAL( 7, value1);
        BOOST_CHECK_EQUAL( 0, mv.i);
    }
}

void test_move_assign()
{
    // stack of the replaced coroutine is unwound, `other` becomes not-a-coroutine
    {
        value1 = 0;
        coro::coroutine< int >::pull_type coro1(
            []( coro::coroutine< int >::push_type & c) {
                X x;
                c( 1);
            });
        coro::coroutine< int >::pull_type coro2( f16);
        coro2();
        BOOST_CHECK_EQUAL( 7, value1);
        coro1 = std::move( coro2);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK( ! coro2);
        BOOST_CHECK( coro1);
        BOOST_CHECK_EQUAL( 2, coro1.get() );
        coro1();
        BOOST_CHECK_EQUAL( 3, coro1.get() );
    }
    {
        int i = 3, j = 0;
        coro::coroutine< int & >::pull_type coro1(
            [&i]( coro::coroutine< int & >::push_type & c) {
                X x;
                c( i);
            });
        coro::coroutine< int & >::pull_type coro2(
            [&j]( coro::coroutine< int & >::push_type & c) { c( j); });
        BOOST_CHECK_EQUAL( 7, value1);
        coro1 = std::move( coro2);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK( ! coro2);
        BOOST_CHECK( coro1);
        BOOST_CHECK_EQUAL( & j, & coro1.get() );
    }
    {
        coro::coroutine< void >::pull_type coro1(
            []( coro::coroutine< void >::push_type & c) {
                X x;
                c();
            });
        coro::coroutine< void >::pull_type coro2( f1);
        BOOST_CHECK_EQUAL( 7, value1);
        coro1 = std::move( coro2);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK( ! coro2);
        BOOST_CHECK( coro1);
    }
    {
        int sum = 0;
        auto fn = [&sum]( coro::coroutine< int >::pull_type & c) {
            X x;
            for ( int i : c)
            { sum += i; }
        };
        coro::coroutine< int >::push_type coro1( fn), coro2( fn);
        coro1( 1);
        BOOST_CHECK_EQUAL( 7, value1);
        coro1 = std::move( coro2);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK( ! coro2);
        BOOST_CHECK( coro1);
        coro1( 2);
        BOOST_CHECK_EQUAL( 3, sum);
    }
    {
        int i = 3;
        auto fn = []( coro::coroutine< int & >::pull_type & c) {
            X x;
            while ( c)
            { ++c.get(); c(); }
        };
        coro::coroutine< int & >::push_type coro1( fn), coro2( fn);
        coro1( i);
        BOOST_CHECK_EQUAL( 7, value1);
        coro1 = std::move( coro2);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK( ! coro2);
        BOOST_CHECK( coro1);
        coro1( i);
        BOOST_CHECK_EQUAL( 5, i);
    }
    {
        coro::coroutine< void >::push_type coro1( f12), coro2( f12);
        coro1();
        BOOST_CHECK_EQUAL( 7, value1);
        coro1 = std::move( coro2);
        BOOST_CHECK_EQUAL( 0, value1);
        BOOST_CHECK( ! coro2);
        BOOST_CHECK( coro1);
    }

    // swap and self-move
    {
        coro::coroutine< int >::pull_type coro1( f4), coro2( f16);
        std::swap( coro1, coro2);
        BOOST_CHECK_EQUAL( 1, coro1.get() );
        BOOST_CHECK_EQUAL( 3, coro2.get() );
        coro::coroutine< int >::pull_type & ref = coro1;
        coro1 = std::move( ref);
        BOOST_CHECK( coro1);
        BOOST_CHECK_EQUAL( 1, coro1.get() );
    }
}

void test_complete()
{
    value1 = 0;

    coro::coroutine< void >::pull_type coro( f2);
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( ( int)1, value1);
}

void test_bind()
{
    value1 = 0;

    coro::coroutine< void >::pull_type coro( std::bind( f2, std::placeholders::_1) );
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( ( int)1, value1);
}

void test_jump()
{
    value1 = 0;

    coro::coroutine< void >::pull_type coro( f3);
    BOOST_CHECK( coro);
    BOOST_CHECK_EQUAL( ( int)1, value1);
    coro();
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( ( int)2, value1);
}

void test_result_int()
{
    coro::coroutine< int >::pull_type coro( f4);
    BOOST_CHECK( coro);
    int result = coro.get();
    BOOST_CHECK( coro);
    BOOST_CHECK_EQUAL( 3, result);
    result = coro().get();
    BOOST_CHECK( coro);
    BOOST_CHECK_EQUAL( 7, result);
    coro();
    BOOST_CHECK( ! coro);
}

void test_result_string()
{
    coro::coroutine< std::string >::pull_type coro( f5);
    BOOST_CHECK( coro);
    std::string result = coro.get();
    BOOST_CHECK( coro);
    BOOST_CHECK_EQUAL( std::string("abc"), result);
    result = coro().get();
    BOOST_CHECK( coro);
    BOOST_CHECK_EQUAL( std::string("xyz"), result);
    coro();
    BOOST_CHECK( ! coro);
}

void test_arg_int()
{
    value1 = 0;

    coro::coroutine< int >::push_type coro( f6);
    BOOST_CHECK( coro);
    coro( 3);
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( 3, value1);
}

void test_arg_string()
{
    value2 = "";

    coro::coroutine< std::string >::push_type coro( f7);
    BOOST_CHECK( coro);
    coro( std::string("abc") );
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( std::string("abc"), value2);
}

void test_fp()
{
    value4 = 0;

    coro::coroutine< std::tuple< double, double > >::push_type coro( f8);
    BOOST_CHECK( coro);
    coro( std::make_tuple( 7.35, 3.14) );
    BOOST_CHECK( coro);
    BOOST_CHECK_EQUAL( ( double) 10.49, value4);

    value4 = 0;
    coro( std::make_tuple( 1.15, 3.14) );
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( ( double) 4.29, value4);
}

void test_ptr()
{
    value5 = nullptr;

    int a = 3;
    coro::coroutine< int * >::push_type coro( f9);
    BOOST_CHECK( coro);
    coro( & a);
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( & a, value5);
}

void test_const_ptr()
{
    value5 = nullptr;

    int a = 3;
    coro::coroutine< int const* >::push_type coro( f91);
    BOOST_CHECK( coro);
    coro( & a);
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( & a, value5);
}

void test_ref()
{
    value5 = nullptr;

    int a_ = 3;
    int & a = a_;
    coro::coroutine< int & >::push_type coro( f10);
    BOOST_CHECK( coro);
    coro( std::ref( a) );
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( & a, value5);
}

void test_const_ref()
{
    value5 = nullptr;

    int a = 3;
    coro::coroutine< int const& >::push_type coro( f101);
    BOOST_CHECK( coro);
    coro( a);
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( & a, value5);
}

void test_no_result()
{
    coro::coroutine< int >::pull_type coro( f20);
    BOOST_CHECK( ! coro);
}

void test_tuple()
{
    value8 = 0;
    value9 = 0;

    int a = 3, b = 7;
    std::tuple< int, int > tpl( a, b);
    BOOST_CHECK_EQUAL( a, std::get< 0 >( tpl) );
    BOOST_CHECK_EQUAL( b, std::get< 1 >( tpl) );
    coro::coroutine< std::tuple< int, int > >::push_type coro( f11);
    BOOST_CHECK( coro);
    coro( tpl);
    BOOST_CHECK( ! coro);
    BOOST_CHECK_EQUAL( a, value8);
    BOOST_CHECK_EQUAL( b, value9);
}

void test_unwind()
{
    value1 = 0;
    {
        coro::coroutine< void >::push_type coro( f12);
        BOOST_CHECK( coro);
        BOOST_CHECK_EQUAL( ( int) 0, value1);
        coro();
        BOOST_CHECK( coro);
        BOOST_CHECK_EQUAL( ( int) 7, value1);
        coro();
        BOOST_CHECK_EQUAL( ( int) 7, value1);
    }
    BOOST_CHECK_EQUAL( ( int) 0, value1);
    int i = 0;
    {
        coro::coroutine< void >::push_type coro(
            [&i](coro::coroutine< void >::pull_type &) mutable {
                i = 7;
        });
    }
    {
        BOOST_CHECK_EQUAL( ( int) 0, value1);
        auto * coro = new coro::coroutine< void >::pull_type(
            [](coro::coroutine< void >::push_type & coro) mutable {
                X x;
                coro();
            });
        BOOST_CHECK_EQUAL( ( int) 7, value1);
        delete coro;
        BOOST_CHECK_EQUAL( ( int) 0, value1);
    }
    {
        BOOST_CHECK_EQUAL( ( int) 0, value1);
        auto * coro = new coro::coroutine< void >::push_type(
            [](coro::coroutine< void >::pull_type & coro) mutable {
                X x;
                coro();
            });
        ( * coro)();
        BOOST_CHECK_EQUAL( ( int) 7, value1);
        delete coro;
        BOOST_CHECK_EQUAL( ( int) 0, value1);
    }
}

void test_exceptions()
{
    std::string msg("abc"), value;
    std::runtime_error ex( msg);
    try
    {
        coro::coroutine< void >::push_type coro(
                [&msg]( coro::coroutine< void >::pull_type &) {
                    throw std::runtime_error( msg);
                });
        BOOST_CHECK( coro);
        coro();
        BOOST_CHECK( ! coro);
        BOOST_CHECK( false);
    }
    catch ( std::runtime_error const& ex)
    { value = ex.what(); }
    BOOST_CHECK_EQUAL( value, msg);
}

void test_throwing_value()
{
    // main-context pushes a value that can not be copied
    {
        throwing_copy good( false), bad( true);
        int received = 0;
        coro::coroutine< throwing_copy >::push_type coro(
            [&received]( coro::coroutine< throwing_copy >::pull_type & c) {
                while ( c)
                {
                    ++received;
                    c();
                }
            });
        coro( good);
        BOOST_CHECK_EQUAL( 1, received);
        BOOST_CHECK_THROW( coro( bad), my_exception);
        BOOST_CHECK_EQUAL( 1, received);
        BOOST_CHECK_EQUAL( 2, throwing_copy::count);
        // coroutine-function was not resumed, coroutine is still usable
        BOOST_CHECK( coro);
        coro( good);
        BOOST_CHECK_EQUAL( 2, received);
        BOOST_CHECK_EQUAL( 3, throwing_copy::count);
        BOOST_CHECK_THROW( coro( bad), my_exception);
    }
    BOOST_CHECK_EQUAL( 0, throwing_copy::count);

    // coroutine-function pushes a value that can not be copied
    {
        throwing_copy good( false), bad( true);
        coro::coroutine< throwing_copy >::pull_type coro(
            [&good,&bad]( coro::coroutine< throwing_copy >::push_type & c) {
                c( good);
                try
                { c( bad); }
                catch ( my_exception const&)
                {}
                c( good);
                c( bad);
            });
        BOOST_CHECK( coro);
        BOOST_CHECK_EQUAL( 3, throwing_copy::count);
        coro();
        BOOST_CHECK( coro);
        BOOST_CHECK_EQUAL( 3, throwing_copy::count);
        BOOST_CHECK_THROW( coro(), my_exception);
        BOOST_CHECK( ! coro);
    }
    BOOST_CHECK_EQUAL( 0, throwing_copy::count);
}

void test_overaligned_value()
{
    typedef coro::default_stack::traits_type    traits_type;

    overaligned value;
    // the top of the stack has a different offset to the alignment in each iteration
    for ( std::size_t i = 0; i < 4; ++i)
    {
        coro::default_stack salloc( traits_type::default_size() + i * 64);
        coro::coroutine< overaligned >::pull_type source(
            salloc,
            [&value]( coro::coroutine< overaligned >::push_type & c)
            { c( value); });
        BOOST_CHECK( source);
        coro::coroutine< overaligned >::push_type sink(
            salloc,
            []( coro::coroutine< overaligned >::pull_type & c)
            { c(); });
        sink( value);
        BOOST_CHECK( sink);
    }
    BOOST_CHECK_EQUAL( 0, overaligned::misaligned);
}

template< typename Coro >
void check_copied_fn()
{
    value2 = "";
    stateful_fn fn( "abc");
    Coro coro( fn);
    // `fn` was passed as lvalue
    BOOST_CHECK_EQUAL( std::string("abc"), fn.state);
}

template< typename Coro >
void check_throwing_fn()
{
    {
        int countdown = 1;
        throwing_fn fn( & countdown);
        BOOST_CHECK_THROW( Coro( counting_stack(), fn), my_exception);
        BOOST_CHECK_EQUAL( 0, counting_stack::count);
    }
    // `fn` might be copied more than once
    for ( int i = 2; i < 6; ++i)
    {
        int countdown = i;
        throwing_fn fn( & countdown);
        try
        { Coro coro( counting_stack(), fn); }
        catch ( my_exception const&)
        {}
        BOOST_CHECK_EQUAL( 0, counting_stack::count);
    }
}

void test_coroutine_fn()
{
    check_copied_fn< coro::coroutine< int >::pull_type >();
    BOOST_CHECK_EQUAL( std::string("abc"), value2);
    check_copied_fn< coro::coroutine< int & >::pull_type >();
    BOOST_CHECK_EQUAL( std::string("abc"), value2);
    check_copied_fn< coro::coroutine< void >::pull_type >();
    BOOST_CHECK_EQUAL( std::string("abc"), value2);
    check_copied_fn< coro::coroutine< int >::push_type >();
    check_copied_fn< coro::coroutine< int & >::push_type >();
    check_copied_fn< coro::coroutine< void >::push_type >();

    check_throwing_fn< coro::coroutine< int >::pull_type >();
    check_throwing_fn< coro::coroutine< int & >::pull_type >();
    check_throwing_fn< coro::coroutine< void >::pull_type >();
    check_throwing_fn< coro::coroutine< int >::push_type >();
    check_throwing_fn< coro::coroutine< int & >::push_type >();
    check_throwing_fn< coro::coroutine< void >::push_type >();
}

void test_input_iterator()
{
    {
        std::vector< int > vec;
        coro::coroutine< int >::pull_type coro( f16);
        coro::coroutine< int >::pull_type::iterator e = std::end( coro);
        for (
            coro::coroutine< int >::pull_type::iterator i = std::begin( coro);
            i != e; ++i)
        { vec.push_back( * i); }
        BOOST_CHECK_EQUAL( ( std::size_t)5, vec.size() );
        BOOST_CHECK_EQUAL( ( int)1, vec[0] );
        BOOST_CHECK_EQUAL( ( int)2, vec[1] );
        BOOST_CHECK_EQUAL( ( int)3, vec[2] );
        BOOST_CHECK_EQUAL( ( int)4, vec[3] );
        BOOST_CHECK_EQUAL( ( int)5, vec[4] );
    }
    {
        std::vector< int > vec;
        coro::coroutine< int >::pull_type coro( f16);
        for ( auto i : coro)
        { vec.push_back( i); }
        BOOST_CHECK_EQUAL( ( std::size_t)5, vec.size() );
        BOOST_CHECK_EQUAL( ( int)1, vec[0] );
        BOOST_CHECK_EQUAL( ( int)2, vec[1] );
        BOOST_CHECK_EQUAL( ( int)3, vec[2] );
        BOOST_CHECK_EQUAL( ( int)4, vec[3] );
        BOOST_CHECK_EQUAL( ( int)5, vec[4] );
    }
    {
        int i1 = 1, i2 = 2, i3 = 3;
        coro::coroutine< int& >::pull_type coro(
            [&i1,&i2,&i3](coro::coroutine< int& >::push_type & c){
                c( i1);
                c( i2);
                c( i3);
            });

        int counter = 1;
        for ( int & i : coro) {
            switch ( counter) {
            case 1:
                BOOST_CHECK_EQUAL( & i1, & i);
                break;
            case 2:
                BOOST_CHECK_EQUAL( & i2, & i);
                break;
            case 3:
                BOOST_CHECK_EQUAL( & i3, & i);
                break;
            default:
                BOOST_ASSERT( false);
            }
            ++counter;
        }
    }
    {
        // algorithms might store a copy of the value
        typedef coro::coroutine< int const& >::pull_type::iterator  iterator;
        static_assert( std::is_same< int, std::iterator_traits< iterator >::value_type >::value, "");
        static_assert( std::is_same< int const&, std::iterator_traits< iterator >::reference >::value, "");
        static_assert( std::is_same< int const*, std::iterator_traits< iterator >::pointer >::value, "");

        std::vector< int > const in{ 1, 1, 2, 2, 3 };
        coro::coroutine< int const& >::pull_type coro(
            [&in]( coro::coroutine< int const& >::push_type & c) {
                for ( int const& i : in)
                { c( i); }
            });
        std::vector< int > out;
        std::unique_copy( std::begin( coro), std::end( coro), std::back_inserter( out) );
        BOOST_CHECK_EQUAL( ( std::size_t)3, out.size() );
        BOOST_CHECK_EQUAL( ( int)1, out[0] );
        BOOST_CHECK_EQUAL( ( int)2, out[1] );
        BOOST_CHECK_EQUAL( ( int)3, out[2] );
    }

#if defined(__cpp_lib_concepts)
    static_assert( std::input_iterator< coro::coroutine< int >::pull_type::iterator >, "");
    static_assert( std::input_iterator< coro::coroutine< int const& >::pull_type::iterator >, "");
#endif
}

void test_output_iterator()
{
    using std::begin;
    using std::end;

    int counter = 0;
    std::vector< int > vec;
    coro::coroutine< int >::push_type coro(
        [&vec]( coro::coroutine< int >::pull_type & c) {
            int x = c.get();
            while ( 5 > x)
            {
                vec.push_back( x);
                x = c().get();
            }
        });
    coro::coroutine< int >::push_type::iterator e( end( coro) );
    for ( coro::coroutine< int >::push_type::iterator i( begin( coro) );
          i != e; ++i)
    {
        i = ++counter;
    }
    BOOST_CHECK_EQUAL( ( std::size_t)4, vec.size() );
    BOOST_CHECK_EQUAL( ( int)1, vec[0] );
    BOOST_CHECK_EQUAL( ( int)2, vec[1] );
    BOOST_CHECK_EQUAL( ( int)3, vec[2] );
    BOOST_CHECK_EQUAL( ( int)4, vec[3] );

    // post-increment
    {
        int sum = 0;
        coro::coroutine< int >::push_type coro(
            [&sum]( coro::coroutine< int >::pull_type & c) {
                sum += c.get();
                c();
                sum += c.get();
            });
        coro::coroutine< int >::push_type::iterator i = begin( coro);
        * i++ = 1;
        BOOST_CHECK_EQUAL( 1, sum);
        BOOST_CHECK( i != end( coro) );
        * i++ = 2;
        BOOST_CHECK_EQUAL( 3, sum);
        BOOST_CHECK( i == end( coro) );
    }
    {
        int x = 1;
        coro::coroutine< int & >::push_type coro(
            []( coro::coroutine< int & >::pull_type & c)
            { c.get() = 7; });
        coro::coroutine< int & >::push_type::iterator i = begin( coro);
        * i++ = x;
        BOOST_CHECK_EQUAL( 7, x);
        BOOST_CHECK( i == end( coro) );
    }

    // move-only type
    {
        int sum = 0;
        coro::coroutine< std::unique_ptr< int > >::push_type coro(
            [&sum]( coro::coroutine< std::unique_ptr< int > >::pull_type & c) {
                for ( std::unique_ptr< int > & p : c)
                { sum += * p; }
            });
        std::vector< std::unique_ptr< int > > ptrs;
        ptrs.push_back( std::unique_ptr< int >( new int( 1) ) );
        ptrs.push_back( std::unique_ptr< int >( new int( 2) ) );
        std::move( ptrs.begin(), ptrs.end(), begin( coro) );
        BOOST_CHECK_EQUAL( 3, sum);
    }

    // std::begin() and std::end()
    {
        int sum = 0;
        std::vector< int > in{ 1, 2, 3 };
        coro::coroutine< int >::push_type coro1(
            [&sum]( coro::coroutine< int >::pull_type & c) {
                for ( int i : c)
                { sum += i; }
            });
        BOOST_CHECK( std::begin( coro1) != std::end( coro1) );
        std::copy( std::begin( in), std::end( in), std::begin( coro1) );
        BOOST_CHECK_EQUAL( 6, sum);
        coro::coroutine< int & >::push_type coro2(
            [&sum]( coro::coroutine< int & >::pull_type & c) {
                for ( int & i : c)
                { sum += i; }
            });
        BOOST_CHECK( std::begin( coro2) != std::end( coro2) );
        std::copy( std::begin( in), std::end( in), std::begin( coro2) );
        BOOST_CHECK_EQUAL( 12, sum);
    }

#if defined(__cpp_lib_concepts)
    static_assert( std::output_iterator< coro::coroutine< int >::push_type::iterator, int >, "");
    static_assert( std::output_iterator< coro::coroutine< int & >::push_type::iterator, int & >, "");
#endif
}

void test_iterator_end()
{
    using std::begin;
    using std::end;

    // coroutine-function exits with an exception
    {
        coro::coroutine< int >::pull_type coro(
            []( coro::coroutine< int >::push_type & c) {
                c( 1);
                throw my_exception();
            });
        coro::coroutine< int >::pull_type::iterator i = begin( coro);
        BOOST_CHECK( i != end( coro) );
        BOOST_CHECK_THROW( ++i, my_exception);
        BOOST_CHECK( ! coro);
        BOOST_CHECK( i == end( coro) );
    }
    {
        int x = 1;
        coro::coroutine< int & >::pull_type coro(
            [&x]( coro::coroutine< int & >::push_type & c) {
                c( x);
                throw my_exception();
            });
        coro::coroutine< int & >::pull_type::iterator i = begin( coro);
        BOOST_CHECK( i != end( coro) );
        BOOST_CHECK_THROW( i++, my_exception);
        BOOST_CHECK( ! coro);
        BOOST_CHECK( i == end( coro) );
    }
    {
        coro::coroutine< int >::push_type coro(
            []( coro::coroutine< int >::pull_type &) { throw my_exception(); });
        coro::coroutine< int >::push_type::iterator i = begin( coro);
        BOOST_CHECK( i != end( coro) );
        BOOST_CHECK_THROW( * i = 1, my_exception);
        BOOST_CHECK( ! coro);
        BOOST_CHECK( i == end( coro) );
        // iterator to a complete coroutine
        BOOST_CHECK( begin( coro) == end( coro) );
    }
    {
        int x = 1;
        coro::coroutine< int & >::push_type coro(
            []( coro::coroutine< int & >::pull_type &) { throw my_exception(); });
        coro::coroutine< int & >::push_type::iterator i = begin( coro);
        BOOST_CHECK( i != end( coro) );
        BOOST_CHECK_THROW( * i = x, my_exception);
        BOOST_CHECK( ! coro);
        BOOST_CHECK( i == end( coro) );
        BOOST_CHECK( begin( coro) == end( coro) );
    }

    // value can not be passed, coroutine is not complete
    {
        coro::coroutine< throwing_move >::push_type coro(
            []( coro::coroutine< throwing_move >::pull_type &) {});
        coro::coroutine< throwing_move >::push_type::iterator i = begin( coro);
        throwing_move value;
        BOOST_CHECK_THROW( * i = value, my_exception);
        BOOST_CHECK( coro);
        BOOST_CHECK( i != end( coro) );
    }
}

std::vector< int > vec;
coro::coroutine< void >::pull_type * child = nullptr;

void start_child_coroutine() {
    child = new coro::coroutine< void >::pull_type([](coro::coroutine< void >::push_type & yield) {
            vec.push_back( 2);
            yield();
            vec.push_back( 2);
            yield();
            vec.push_back( 2);
            yield();
            vec.push_back( 2);
            yield();
            vec.push_back( 2);
            yield();
            vec.push_back( 2);
            });
}

coro::coroutine< void >::pull_type start_parent_coroutine() {
    return coro::coroutine< void >::pull_type([=](coro::coroutine< void >::push_type & yield) {
            vec.push_back( 1);
            start_child_coroutine();
            yield();
            vec.push_back( 1);
            });
}

void test_chaining()
{
    auto parent = start_parent_coroutine();
    while ( * child) {
        ( * child)();
    }
    delete child;
    child = nullptr;
    BOOST_CHECK_EQUAL( ( std::size_t)7, vec.size() );
    BOOST_CHECK_EQUAL( 1, vec[0]);
    BOOST_CHECK_EQUAL( 2, vec[1]);
    BOOST_CHECK_EQUAL( 2, vec[2]);
    BOOST_CHECK_EQUAL( 2, vec[3]);
    BOOST_CHECK_EQUAL( 2, vec[4]);
    BOOST_CHECK_EQUAL( 2, vec[5]);
    BOOST_CHECK_EQUAL( 2, vec[6]);
}

boost::unit_test::test_suite * init_unit_test_suite( int, char* [])
{
    boost::unit_test::test_suite * test =
        BOOST_TEST_SUITE("Boost.Coroutine2: coroutine test suite");

    test->add( BOOST_TEST_CASE( & test_move) );
    test->add( BOOST_TEST_CASE( & test_move_assign) );
    test->add( BOOST_TEST_CASE( & test_complete) );
    test->add( BOOST_TEST_CASE( & test_bind) );
    test->add( BOOST_TEST_CASE( & test_jump) );
    test->add( BOOST_TEST_CASE( & test_result_int) );
    test->add( BOOST_TEST_CASE( & test_result_string) );
    test->add( BOOST_TEST_CASE( & test_arg_int) );
    test->add( BOOST_TEST_CASE( & test_arg_string) );
    test->add( BOOST_TEST_CASE( & test_fp) );
    test->add( BOOST_TEST_CASE( & test_ptr) );
    test->add( BOOST_TEST_CASE( & test_const_ptr) );
    test->add( BOOST_TEST_CASE( & test_no_result) );
    test->add( BOOST_TEST_CASE( & test_ref) );
    test->add( BOOST_TEST_CASE( & test_const_ref) );
    test->add( BOOST_TEST_CASE( & test_tuple) );
    test->add( BOOST_TEST_CASE( & test_unwind) );
    test->add( BOOST_TEST_CASE( & test_exceptions) );
    test->add( BOOST_TEST_CASE( & test_throwing_value) );
    test->add( BOOST_TEST_CASE( & test_overaligned_value) );
    test->add( BOOST_TEST_CASE( & test_coroutine_fn) );
    test->add( BOOST_TEST_CASE( & test_input_iterator) );
    test->add( BOOST_TEST_CASE( & test_output_iterator) );
    test->add( BOOST_TEST_CASE( & test_iterator_end) );
    test->add( BOOST_TEST_CASE( & test_chaining) );

    return test;
}

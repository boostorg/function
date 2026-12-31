// Copyright 2026 Peter Dimov
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// https://github.com/boostorg/function/issues/58

#ifdef _MSC_VER
# pragma warning(disable: 4351) // new behavior: elements of array 'X::pad' will be default initialized
#endif

#include <boost/function.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/config.hpp>
#include <memory>
#include <stdexcept>
#include <utility>
#include <cstddef>

static int alloc_count = 0;
static int dealloc_count = 0;

template<class T> struct counting_allocator: public std::allocator<T>
{
    template<class U> struct rebind
    {
        typedef counting_allocator<U> other;
    };

    counting_allocator()
    {
    }

    template<class U> counting_allocator( counting_allocator<U> )
    {
    }

    T* allocate( std::size_t n )
    {
        alloc_count++;
        return std::allocator<T>::allocate( n );
    }

    void deallocate( T* p, std::size_t n )
    {
        dealloc_count++;
        std::allocator<T>::deallocate( p, n );
    }
};


struct X
{
    static int instances;
    static bool armed;

    char pad[64] = {};

    X()
    {
        ++instances;
    }

    X( X const& )
    {
        if( armed )
        {
            throw std::runtime_error( "copy throw" );
        }

        ++instances;
    }

    X( X&& ) BOOST_NOEXCEPT
    {
        ++instances;
    }

    ~X()
    {
        --instances;
    }

    void operator()() const
    {
    }
};

int X::instances = 0;
bool X::armed = false;

int main()
{
    BOOST_TEST_EQ( X::instances, 0 );
    BOOST_TEST_EQ( alloc_count, dealloc_count );

    {
        X f;

        X::armed = true;

        try
        {
            boost::function<void()> fn( std::move( f ), counting_allocator<char>() );
            (void)fn;
        }
        catch( std::exception const& )
        {
        }

        X::armed = false;
    }

    BOOST_TEST_EQ( X::instances, 0 );
    BOOST_TEST_EQ( alloc_count, dealloc_count );

    {
        X f;
        boost::function<void()> fn( std::move( f ), counting_allocator<char>() );

        X::armed = true;

        try
        {
            boost::function<void()> fn2( fn );
            (void)fn2;
        }
        catch( std::exception const& )
        {
        }

        X::armed = false;
    }

    BOOST_TEST_EQ( X::instances, 0 );
    BOOST_TEST_EQ( alloc_count, dealloc_count );

    return boost::report_errors();
}

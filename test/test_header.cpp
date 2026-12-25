
//          Copyright Oliver Kowalke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

// compiled once for each public header, see Jamfile.v2

#define STRINGIZE_( x) #x
#define STRINGIZE( x) STRINGIZE_( x)

#include STRINGIZE( boost/coroutine2/BOOST_COROUTINES2_TEST_HEADER.hpp)

int main() {
    return 0;
}


//          Copyright Oliver Kowalke 2026.
// Distributed under the Boost Software License, Version 1.0.
//    (See accompanying file LICENSE_1_0.txt or copy at
//          http://www.boost.org/LICENSE_1_0.txt)

// compiled once for each public header, see Jamfile.v2
// (the names are not computed by a macro, b2 has to find the dependencies)

#if defined(TEST_all)
#include <boost/coroutine2/all.hpp>
#elif defined(TEST_coroutine)
#include <boost/coroutine2/coroutine.hpp>
#elif defined(TEST_fixedsize_stack)
#include <boost/coroutine2/fixedsize_stack.hpp>
#elif defined(TEST_pooled_fixedsize_stack)
#include <boost/coroutine2/pooled_fixedsize_stack.hpp>
#elif defined(TEST_protected_fixedsize_stack)
#include <boost/coroutine2/protected_fixedsize_stack.hpp>
#elif defined(TEST_segmented_stack)
#include <boost/coroutine2/segmented_stack.hpp>
#else
#error "header not specified"
#endif

int main() {
    return 0;
}

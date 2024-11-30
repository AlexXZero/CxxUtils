#include "UTest.hpp"
#include <CxxUtils/demangle.h>

namespace TestNameSpace {

template<typename T>
class TestClass {};

}

UTEST(Demangle)
{
    // Given:
    const char* expected = "TestNameSpace::TestClass<int>";
    const char* demangled = CxxUtils::demangle(typeid(TestNameSpace::TestClass<int>).name());

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, demangled);
}

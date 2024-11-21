#include "UTest.hpp"
#include <CxxUtils/option_parser.h>

UTEST(OptionParser)
{
    // Given:
    int argc = 4;
    const char* argv[] = {"appName", "-p", "111", "-k", nullptr};

    // When:
    CxxUtils::OptionParser options {argc, argv,
        CxxUtils::Option{'p', {"port",     "Set server port",       "1234"}},
        CxxUtils::Option{'l', {"login",    "Set user name",         "user"}},
        CxxUtils::Option{'s', {"password", "Set user password",     ""}},
        CxxUtils::Option{'f', {            "Set foreground mode"    }},
        CxxUtils::Option{'k', {            "Set kernel mode"        }},
    };

    // Then:
    UTEST_ASSERT_EQUAL(111, options['p']);
    UTEST_ASSERT_EQUAL_STRING("111", options['p']);
    UTEST_ASSERT_EQUAL_STRING("user", options['l']);
    UTEST_ASSERT_EQUAL_STRING("", options['s']);
    UTEST_ASSERT_FALSE(options['f']);
    UTEST_ASSERT_TRUE(options['k']);
    UTEST_ASSERT_EQUAL_STRING("true", options['k']);
}

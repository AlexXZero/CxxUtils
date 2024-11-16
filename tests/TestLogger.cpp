#include "UTest.hpp"
#include <CxxUtils/logger.h>

UTEST(TestLogger)
{
    // When:
    CxxUtils::LogPanic() << "Test panic message";
    CxxUtils::LogError() << "Test error message";
    CxxUtils::LogWarning() << "Test warning message";
    CxxUtils::LogInfo() << "Test info message";
    CxxUtils::LogDebug() << "Test debug message";
    CxxUtils::LogTrace() << "Test trace message";

    CxxUtils::LogWarning("Formatted %s message", "warning") << " again" << 234u << "," << 1.2;
    CxxUtils::LogWarning("Formatted %s message", "warning").append(" again %u, %0.1f", 234u, 1.2f);
    warning("Formatted %s message", "warning");
    info("Formatted %s message", "info");

    CxxUtils::LogWarning("Log super long message %s",
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
            "ccccccccccccccccccccccccccccccccccccccccccccccccccc"
            "ddddddddddddddddddddddddddddddddddddddddddddddddddd"
            "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
            "fffffffffffffffffffffffffffffffffffffffffffffffffff"
            "ggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj"
            "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
            "lllllllllllllllllllllllllllllllllllllllllllllllllll"
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
            "ccccccccccccccccccccccccccccccccccccccccccccccccccc"
            "ddddddddddddddddddddddddddddddddddddddddddddddddddd"
            "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
            "fffffffffffffffffffffffffffffffffffffffffffffffffff"
            "ggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj"
            "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
            "lllllllllllllllllllllllllllllllllllllllllllllllllll"
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
            "ccccccccccccccccccccccccccccccccccccccccccccccccccc"
            "ddddddddddddddddddddddddddddddddddddddddddddddddddd"
            "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
            "fffffffffffffffffffffffffffffffffffffffffffffffffff"
            "ggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj"
            "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
            "lllllllllllllllllllllllllllllllllllllllllllllllllll"
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
            "ccccccccccccccccccccccccccccccccccccccccccccccccccc"
            "ddddddddddddddddddddddddddddddddddddddddddddddddddd"
            "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
            "fffffffffffffffffffffffffffffffffffffffffffffffffff"
            "ggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj"
            "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
            "lllllllllllllllllllllllllllllllllllllllllllllllllll"
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
            "ccccccccccccccccccccccccccccccccccccccccccccccccccc"
            "ddddddddddddddddddddddddddddddddddddddddddddddddddd"
            "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
            "fffffffffffffffffffffffffffffffffffffffffffffffffff"
            "ggggggggggggggggggggggggggggggggggggggggggggggggggg"
            "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj"
            "kkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkkk"
            "lllllllllllllllllllllllllllllllllllllllllllllllllll"
        ) << " again";

    // Then:
    UTEST_ASSERT_TRUE(true);
}

#include "UTest.hpp"
#include <CxxUtils/registrar.h>

UTEST(TestRegistrarRegistration)
{
    // Given:
    bool registrationCalled = false;

    // When:
    CxxUtils::Registrar registrar([&] { registrationCalled = true; });

    // Then: registration function is called
    UTEST_ASSERT_TRUE(registrationCalled);
}

UTEST(TestRegistrarUnregistration)
{
    // Given:
    bool unregistrationCalled = false;

    // When:
    {
        CxxUtils::Registrar registrar([] {}, [&] { unregistrationCalled = true; });

        UTEST_ASSERT_FALSE(unregistrationCalled);
    }

    // Then: unregistration function is called on destruction
    UTEST_ASSERT_TRUE(unregistrationCalled);
}

UTEST(TestMultipleRegistrars)
{
    // Given:
    bool registration1Called = false;
    bool unregistration1Called = false;
    bool registration2Called = false;
    bool unregistration2Called = false;

    // When:
    {
        CxxUtils::Registrar registrar1(
            [&] { registration1Called = true; },
            [&] { unregistration1Called = true; });
        CxxUtils::Registrar registrar2(
            [&] { registration2Called = true; },
            [&] { unregistration2Called = true; });

        UTEST_ASSERT_FALSE(unregistration1Called);
        UTEST_ASSERT_FALSE(unregistration2Called);
    }

    // Then:
    UTEST_ASSERT_TRUE(registration1Called);
    UTEST_ASSERT_TRUE(registration2Called);
    UTEST_ASSERT_TRUE(unregistration1Called);
    UTEST_ASSERT_TRUE(unregistration2Called);
}

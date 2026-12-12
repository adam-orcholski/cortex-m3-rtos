#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

#include "kernel.hpp"
#include "hardware_mock.hpp"

TEST_GROUP(Kernel)
{
    void setup()
    {
        mock("hardware").ignoreOtherCalls();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(Kernel, GetCoreFrequencyHz)
{
    UNSIGNED_LONGS_EQUAL(72000000U, kernel::getCoreFrequencyHz());
}

TEST(Kernel, InitCallsHardwareInit)
{
    mock("hardware").expectOneCall("init");
    kernel::init();
}

TEST(Kernel, GetTimeAfterInit)
{
    mock("hardware").expectOneCall("init");
    kernel::init();
    UNSIGNED_LONGS_EQUAL(0U, kernel::getTime());
}

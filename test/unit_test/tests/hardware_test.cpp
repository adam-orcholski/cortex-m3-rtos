#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

#include "hardware_mock.hpp"

TEST_GROUP(HardwareMock)
{
    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
    }
};

TEST(HardwareMock, InitIsRecorded)
{
    mock("hardware").expectOneCall("init");
    kernel::internal::hardware::init();
}

TEST(HardwareMock, StartAndSyscallAreRecorded)
{
    mock("hardware").expectOneCall("start");
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::LoadNextTask));

    kernel::internal::hardware::start();
    kernel::internal::hardware::syscall(kernel::internal::hardware::SyscallId::LoadNextTask);
}

TEST(HardwareMock, StackInitSetsPointer)
{
    mock("hardware").expectOneCall("Stack::init")
        .withUnsignedIntParameter("routine", 0x08000001U);
    mock("hardware").expectOneCall("Stack::getStackPointer");

    kernel::internal::hardware::task::Stack stack{};
    stack.init(0x08000001U);
    CHECK(0U != stack.getStackPointer());
}

TEST(HardwareMock, MemoryBarrierIsRecorded)
{
    mock("hardware").expectOneCall("memoryBarrier");
    kernel::internal::hardware::utility::memoryBarrier();
}

#include "CppUTest/TestHarness.h"
#include "CppUTestExt/MockSupport.h"

#include "kernel.hpp"
#include "hardware_mock.hpp"
#include "kernel_test_api.hpp"
#include "handle/handle.hpp"

namespace
{
    void dummy_task(void * a_parameter)
    {
        (void)a_parameter;
    }

    kernel::Handle typed_handle(kernel::internal::handle::ObjectType a_type, uint32_t a_id = 0U)
    {
        return kernel::internal::handle::create(a_type, a_id);
    }
}

TEST_GROUP(Kernel)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(Kernel, GetCoreFrequencyHz)
{
    UNSIGNED_LONGS_EQUAL(72000000U, kernel::getCoreFrequencyHz());
}

TEST(Kernel, GetTimeStartsAtZeroAndAdvancesOnTick)
{
    UNSIGNED_LONGS_EQUAL(0U, kernel::getTime());
    kernel::test::tick();
    UNSIGNED_LONGS_EQUAL(1U, kernel::getTime());
    kernel::test::tick();
    UNSIGNED_LONGS_EQUAL(2U, kernel::getTime());
}

TEST(Kernel, InitCallsHardwareInitAndCreatesIdleTask)
{
    mock("hardware").expectOneCall("init");
    kernel::init();
    CHECK(kernel::task::create(dummy_task));
}

TEST(Kernel, InitReturnsWhenKernelAlreadyStarted)
{
    kernel::init();
    kernel::start();
    kernel::init();
}

TEST(Kernel, InitFailsWhenTaskTableIsFull)
{
    for (uint32_t i = 0U; i < 10U; ++i)
    {
        CHECK(kernel::task::create(dummy_task));
    }
    CHECK_FALSE(kernel::task::create(dummy_task));

    mock("hardware").expectOneCall("init");
    mock("hardware").expectOneCall("debug::setBreakpoint");
    kernel::init();
}

TEST(Kernel, StartCallsHardwareStartAndLoadNextTask)
{
    kernel::init();
    mock("hardware").expectOneCall("start");
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::LoadNextTask));
    kernel::start();
}

TEST(Kernel, StartReturnsWhenKernelAlreadyStarted)
{
    kernel::init();
    kernel::start();
    kernel::start();
}

TEST_GROUP(Task)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
        kernel::init();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(Task, CreateStoresHandleAndAcceptsNullHandle)
{
    kernel::Handle handle{};
    int parameter = 7;
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, &handle, &parameter));
    CHECK(kernel::internal::handle::ObjectType::Task ==
          kernel::internal::handle::getObjectType(handle));
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, nullptr, nullptr, false));
}

TEST(Task, CreateSuspendedDoesNotContextSwitchAfterStart)
{
    kernel::Handle handle{};
    kernel::start();
    CHECK(kernel::task::create(
        dummy_task, kernel::task::Priority::High, &handle, nullptr, true));
}

TEST(Task, CreateReadyAfterStartIssuesContextSwitch)
{
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::High));
}

TEST(Task, CreateIdleAfterStartDoesNotContextSwitch)
{
    kernel::start();
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Idle));
}

TEST(Task, CreateFailsWhenTaskTableIsFull)
{
    for (uint32_t i = 0U; i < 9U; ++i)
    {
        CHECK(kernel::task::create(dummy_task));
    }
    CHECK_FALSE(kernel::task::create(dummy_task));
}

TEST(Task, GetCurrentReturnsTaskHandle)
{
    kernel::Handle current = kernel::task::getCurrent();
    CHECK(kernel::internal::handle::ObjectType::Task ==
          kernel::internal::handle::getObjectType(current));
}

TEST(Task, TerminateRejectsNonTaskHandle)
{
    kernel::Handle handle = typed_handle(kernel::internal::handle::ObjectType::Timer);
    kernel::task::terminate(handle);
}

TEST(Task, TerminateOtherTaskBeforeStart)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, &handle));
    kernel::task::terminate(handle);
}

TEST(Task, TerminateSelfBeforeStartDoesNotLoadNextTask)
{
    kernel::Handle current = kernel::task::getCurrent();
    kernel::task::terminate(current);
}

TEST(Task, TerminateSelfAfterStartLoadsNextTask)
{
    kernel::start();
    kernel::Handle current = kernel::task::getCurrent();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::LoadNextTask));
    kernel::task::terminate(current);
}

TEST(Task, SuspendRejectsNonTaskHandle)
{
    kernel::Handle handle = typed_handle(kernel::internal::handle::ObjectType::Event);
    kernel::task::suspend(handle);
}

TEST(Task, SuspendDoesNothingBeforeStart)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, &handle));
    kernel::task::suspend(handle);
}

TEST(Task, SuspendOtherTaskAfterStart)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, &handle));
    kernel::start();
    kernel::task::suspend(handle);
}

TEST(Task, SuspendSelfAfterStartIssuesContextSwitch)
{
    kernel::start();
    kernel::Handle current = kernel::task::getCurrent();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    kernel::task::suspend(current);
}

TEST(Task, ResumeRejectsNonTaskHandle)
{
    kernel::Handle handle = typed_handle(kernel::internal::handle::ObjectType::Queue);
    kernel::task::resume(handle);
}

TEST(Task, ResumeDoesNothingBeforeStart)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, &handle, nullptr, true));
    kernel::task::resume(handle);
}

TEST(Task, ResumeSelfDoesNothing)
{
    kernel::start();
    kernel::Handle current = kernel::task::getCurrent();
    kernel::task::resume(current);
}

TEST(Task, ResumeNonSuspendedTaskDoesNothing)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(dummy_task, kernel::task::Priority::Low, &handle));
    kernel::start();
    kernel::task::resume(handle);
}

TEST(Task, ResumeSuspendedTaskAgainstIdleIssuesContextSwitch)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(
        dummy_task, kernel::task::Priority::Low, &handle, nullptr, true));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    kernel::task::resume(handle);
}

TEST(Task, ResumeSuspendedHigherPriorityIssuesContextSwitch)
{
    kernel::Handle handle{};
    CHECK(kernel::task::create(
        dummy_task, kernel::task::Priority::High, &handle, nullptr, true));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    kernel::task::resume(handle);
}

TEST(Task, SleepAtMostRoundRobinIntervalSpins)
{
    kernel::task::sleep(0U);
    kernel::task::sleep(10U);
}

TEST(Task, SleepAboveRoundRobinIntervalWaits)
{
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    kernel::task::sleep(11U);
}

TEST_GROUP(Timer)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
        kernel::init();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(Timer, CreateStartRestartStopDestroy)
{
    kernel::Handle timer{};
    CHECK(kernel::timer::create(timer, 20U));
    CHECK(kernel::internal::handle::ObjectType::Timer ==
          kernel::internal::handle::getObjectType(timer));
    kernel::timer::start(timer);
    kernel::timer::restart(timer);
    kernel::timer::stop(timer);
    kernel::timer::destroy(timer);
}

TEST(Timer, CreateFailsWhenTimerTableIsFull)
{
    kernel::Handle timers[8]{};
    for (uint32_t i = 0U; i < 8U; ++i)
    {
        CHECK(kernel::timer::create(timers[i], 10U + i));
    }
    kernel::Handle extra{};
    CHECK_FALSE(kernel::timer::create(extra, 1U));
}

TEST(Timer, DestroyStartRestartStopRejectNonTimerHandle)
{
    kernel::Handle handle = typed_handle(kernel::internal::handle::ObjectType::Task);
    kernel::timer::destroy(handle);
    kernel::timer::start(handle);
    kernel::timer::restart(handle);
    kernel::timer::stop(handle);
}

TEST_GROUP(Event)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
        kernel::init();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(Event, CreateOpenSetResetDestroy)
{
    static const char name[] = "sync";
    kernel::Handle event{};
    CHECK(kernel::event::create(event, false, name));
    CHECK(kernel::internal::handle::ObjectType::Event ==
          kernel::internal::handle::getObjectType(event));

    kernel::Handle opened{};
    CHECK(kernel::event::open(opened, name));
    kernel::event::set(event);
    kernel::event::reset(event);
    kernel::event::destroy(event);
}

TEST(Event, CreateManualResetEvent)
{
    kernel::Handle event{};
    CHECK(kernel::event::create(event, true));
}

TEST(Event, OpenRejectsNullAndUnknownName)
{
    kernel::Handle event{};
    CHECK_FALSE(kernel::event::open(event, nullptr));
    static const char missing[] = "missing";
    CHECK_FALSE(kernel::event::open(event, missing));
}

TEST(Event, CreateFailsWhenEventTableIsFull)
{
    kernel::Handle events[8]{};
    for (uint32_t i = 0U; i < 8U; ++i)
    {
        CHECK(kernel::event::create(events[i]));
    }
    kernel::Handle extra{};
    CHECK_FALSE(kernel::event::create(extra));
}

TEST(Event, DestroySetResetRejectNonEventHandle)
{
    kernel::Handle handle = typed_handle(kernel::internal::handle::ObjectType::Timer);
    kernel::event::destroy(handle);
    kernel::event::set(handle);
    kernel::event::reset(handle);
}

TEST_GROUP(CriticalSection)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
        kernel::init();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(CriticalSection, InitEnterLeaveDeinit)
{
    kernel::critical_section::Context cs{};
    CHECK(kernel::critical_section::init(cs, 4U));
    kernel::critical_section::enter(cs);
    kernel::critical_section::leave(cs);
    kernel::critical_section::enter(cs);
    kernel::critical_section::leave(cs);
    kernel::critical_section::deinit(cs);
}

TEST(CriticalSection, NestedLeaveReleasesEventOnLastLeave)
{
    kernel::critical_section::Context cs{};
    CHECK(kernel::critical_section::init(cs, 4U));
    cs.m_lockCount = 2U;
    kernel::critical_section::leave(cs);
    UNSIGNED_LONGS_EQUAL(1U, cs.m_lockCount);
    kernel::critical_section::leave(cs);
    UNSIGNED_LONGS_EQUAL(0U, cs.m_lockCount);
}

TEST(CriticalSection, InitFailsWhenEventTableIsFull)
{
    kernel::Handle events[8]{};
    for (uint32_t i = 0U; i < 8U; ++i)
    {
        CHECK(kernel::event::create(events[i]));
    }
    kernel::critical_section::Context cs{};
    CHECK_FALSE(kernel::critical_section::init(cs, 1U));
}

TEST_GROUP(Sync)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
        kernel::init();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(Sync, WaitForMultipleObjectsRejectsNullArray)
{
    CHECK(kernel::sync::WaitResult::WaitFailed ==
          kernel::sync::waitForMultipleObjects(nullptr, 1U));
}

TEST(Sync, WaitForMultipleObjectsRejectsZeroCount)
{
    kernel::Handle handle{};
    CHECK(kernel::event::create(handle));
    CHECK(kernel::sync::WaitResult::WaitFailed ==
          kernel::sync::waitForMultipleObjects(&handle, 0U));
}

TEST(Sync, WaitForMultipleObjectsRejectsTooManyHandles)
{
    kernel::Handle handles[8]{};
    CHECK(kernel::sync::WaitResult::WaitFailed ==
          kernel::sync::waitForMultipleObjects(handles, 8U));
}

TEST(Sync, WaitForSingleObjectIssuesContextSwitch)
{
    kernel::Handle event{};
    CHECK(kernel::event::create(event));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    CHECK(kernel::sync::WaitResult::ObjectSet ==
          kernel::sync::waitForSingleObject(event, true));
}

TEST(Sync, WaitForSingleObjectTimedWait)
{
    kernel::Handle event{};
    CHECK(kernel::event::create(event));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    (void)kernel::sync::waitForSingleObject(event, false, 25U);
}

TEST(Sync, WaitForSingleObjectOnTimerAndQueue)
{
    kernel::Handle timer{};
    kernel::static_queue::Buffer<uint8_t, 1> buffer;
    kernel::Handle queue{};
    CHECK(kernel::timer::create(timer, 5U));
    CHECK(kernel::static_queue::create(queue, buffer));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    (void)kernel::sync::waitForSingleObject(timer);
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    (void)kernel::sync::waitForSingleObject(queue);
}

TEST(Sync, WaitForMultipleObjectsWaitForAllWithIndex)
{
    kernel::Handle events[2]{};
    CHECK(kernel::event::create(events[0]));
    CHECK(kernel::event::create(events[1], true));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    uint32_t index = 99U;
    (void)kernel::sync::waitForMultipleObjects(
        events, 2U, true, false, 50U, &index);
}

TEST(Sync, WaitForMultipleObjectsWaitForAny)
{
    kernel::Handle events[2]{};
    CHECK(kernel::event::create(events[0]));
    CHECK(kernel::event::create(events[1]));
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    (void)kernel::sync::waitForMultipleObjects(events, 2U, false);
}

TEST(Sync, WaitForMultipleObjectsAcceptsSevenHandles)
{
    kernel::Handle events[7]{};
    for (uint32_t i = 0U; i < 7U; ++i)
    {
        CHECK(kernel::event::create(events[i]));
    }
    kernel::start();
    mock("hardware").expectOneCall("syscall")
        .withIntParameter("id", static_cast<int>(kernel::internal::hardware::SyscallId::ExecuteContextSwitch));
    (void)kernel::sync::waitForMultipleObjects(events, 7U, false, true);
}

TEST_GROUP(StaticQueue)
{
    void setup()
    {
        kernel::test::reset();
        mock("hardware").ignoreOtherCalls();
        kernel::init();
    }

    void teardown()
    {
        mock().checkExpectations();
        mock().clear();
        kernel::test::reset();
    }
};

TEST(StaticQueue, CreateRejectsInvalidArguments)
{
    kernel::Handle handle{};
    uint8_t storage[4]{};
    CHECK_FALSE(kernel::static_queue::create(handle, 0U, 1U, storage));
    CHECK_FALSE(kernel::static_queue::create(handle, 1U, 0U, storage));
    CHECK_FALSE(kernel::static_queue::create(handle, 1U, 1U, nullptr));
}

TEST(StaticQueue, CreateOpenSendReceiveSizeAndFlags)
{
    static const char name[] = "RX queue";
    kernel::static_queue::Buffer<uint8_t, 2> buffer;
    kernel::Handle queue{};
    CHECK(kernel::static_queue::create(queue, buffer, name));
    CHECK(kernel::internal::handle::ObjectType::Queue ==
          kernel::internal::handle::getObjectType(queue));

    kernel::Handle opened{};
    CHECK(kernel::static_queue::open(opened, name));

    bool empty = false;
    bool full = true;
    size_t queued = 99U;
    CHECK(kernel::static_queue::isEmpty(queue, empty));
    CHECK(empty);
    CHECK(kernel::static_queue::isFull(queue, full));
    CHECK_FALSE(full);
    CHECK(kernel::static_queue::size(queue, queued));
    UNSIGNED_LONGS_EQUAL(0U, queued);

    uint8_t byte = 0x11U;
    CHECK(kernel::static_queue::send(queue, byte));
    byte = 0x22U;
    CHECK(kernel::static_queue::send(queue, byte));
    CHECK_FALSE(kernel::static_queue::send(queue, byte));
    CHECK(kernel::static_queue::isFull(queue, full));
    CHECK(full);

    uint8_t received = 0U;
    CHECK(kernel::static_queue::receive(queue, received));
    BYTES_EQUAL(0x11U, received);
    CHECK(kernel::static_queue::receive(queue, received));
    BYTES_EQUAL(0x22U, received);
    CHECK_FALSE(kernel::static_queue::receive(queue, received));
    CHECK(kernel::static_queue::isEmpty(queue, empty));
    CHECK(empty);

    kernel::static_queue::destroy(queue);
}

TEST(StaticQueue, CreateFailsWhenQueueTableIsFull)
{
    kernel::static_queue::Buffer<uint8_t, 1> buffers[4];
    kernel::Handle queues[4]{};
    for (uint32_t i = 0U; i < 4U; ++i)
    {
        CHECK(kernel::static_queue::create(queues[i], buffers[i]));
    }
    kernel::static_queue::Buffer<uint8_t, 1> extra_buffer;
    kernel::Handle extra{};
    CHECK_FALSE(kernel::static_queue::create(extra, extra_buffer));
}

TEST(StaticQueue, OpenRejectsNullAndUnknownName)
{
    kernel::Handle handle{};
    CHECK_FALSE(kernel::static_queue::open(handle, nullptr));
    static const char missing[] = "missing";
    CHECK_FALSE(kernel::static_queue::open(handle, missing));
}

TEST(StaticQueue, OperationsRejectNonQueueHandle)
{
    kernel::Handle handle = typed_handle(kernel::internal::handle::ObjectType::Event);
    uint8_t byte = 1U;
    size_t queued = 0U;
    bool flag = false;
    kernel::static_queue::destroy(handle);
    CHECK_FALSE(kernel::static_queue::send(handle, byte));
    CHECK_FALSE(kernel::static_queue::receive(handle, byte));
    CHECK_FALSE(kernel::static_queue::size(handle, queued));
    CHECK_FALSE(kernel::static_queue::isFull(handle, flag));
    CHECK_FALSE(kernel::static_queue::isEmpty(handle, flag));
}

TEST(StaticQueue, SendAndReceiveRejectNullData)
{
    kernel::static_queue::Buffer<uint8_t, 2> buffer;
    kernel::Handle queue{};
    CHECK(kernel::static_queue::create(queue, buffer));
    CHECK_FALSE(kernel::static_queue::send(queue, static_cast<volatile void *>(nullptr)));
    CHECK_FALSE(kernel::static_queue::receive(queue, static_cast<volatile void *>(nullptr)));
}

TEST_GROUP(KernelHardware)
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

TEST(KernelHardware, InterruptPriorityEnableAndWait)
{
    mock("hardware").expectOneCall("interrupt::priority::set")
        .withIntParameter("id", 23)
        .withIntParameter("preemption", static_cast<int>(kernel::hardware::interrupt::priority::Preemption::User))
        .withIntParameter("sub", static_cast<int>(kernel::hardware::interrupt::priority::Sub::Low));
    mock("hardware").expectOneCall("interrupt::enable")
        .withIntParameter("id", 23);
    mock("hardware").expectOneCall("interrupt::wait");

    kernel::hardware::interrupt::priority::set(
        23,
        kernel::hardware::interrupt::priority::Preemption::User,
        kernel::hardware::interrupt::priority::Sub::Low);
    kernel::hardware::interrupt::enable(23);
    kernel::hardware::interrupt::wait();
}

TEST(KernelHardware, CriticalSectionRaiiAndDebug)
{
    mock("hardware").expectOneCall("critical_section::enter")
        .withIntParameter("preemption", static_cast<int>(kernel::hardware::interrupt::priority::Preemption::Kernel));
    mock("hardware").expectOneCall("critical_section::leave");
    mock("hardware").expectOneCall("debug::putChar")
        .withIntParameter("c", static_cast<int>('x'));
    const char message[] = "hi";
    mock("hardware").expectOneCall("debug::print")
        .withPointerParameter("s", const_cast<char *>(message));
    mock("hardware").expectOneCall("debug::setBreakpoint");

    {
        kernel::hardware::CriticalSection cs{
            kernel::hardware::interrupt::priority::Preemption::Kernel};
        (void)cs;
    }
    kernel::hardware::debug::putChar('x');
    kernel::hardware::debug::print(message);
    kernel::hardware::debug::setBreakpoint();
}

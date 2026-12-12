// QEMU test based on examples/create_task.
// Pass: task2 is created, task0/task3 ping then stop after terminate, task2 runs after resume.
// Fail: create fails, terminate leaves a task running, or resume does not wake task2.
#include <kernel.hpp>
#include "qemu_support.hpp"

struct Task_ids
{
    kernel::Handle task0;
    kernel::Handle task2;
    kernel::Handle task3;
};

volatile uint32_t g_task0_pings{};
volatile uint32_t g_task3_pings{};
volatile uint32_t g_task2_loops{};
volatile bool g_task2_created{};
volatile bool g_task2_suspended{};

void task0( void * a_parameter);
void task1( void * a_parameter);
void task2( void * a_parameter);
void task3( void * a_parameter);
void cleanupTask( void * a_parameter);

int main()
{
    static Task_ids task_ids;

    kernel::init();
    qemu_test::check( kernel::task::create( task0, kernel::task::Priority::Low, &task_ids.task0), "create task0");
    qemu_test::check( kernel::task::create( task1, kernel::task::Priority::Low, nullptr, &task_ids), "create task1");
    qemu_test::check( kernel::task::create( task3, kernel::task::Priority::Low, &task_ids.task3), "create task3");
    qemu_test::check( kernel::task::create( cleanupTask, kernel::task::Priority::Low, nullptr, &task_ids), "create cleanup");
    kernel::start();
    for( ;;);
}

void cleanupTask( void * a_parameter)
{
    Task_ids & ids = *reinterpret_cast< Task_ids *>( a_parameter);

    while ( false == g_task2_created || false == g_task2_suspended
        || 0U == g_task0_pings || 0U == g_task3_pings)
    {
        kernel::task::sleep( 10U);
    }

    const uint32_t task2_before = g_task2_loops;

    kernel::hardware::debug::print( "terminate task 0 and 3\r\n");
    kernel::task::terminate( ids.task0);
    kernel::task::terminate( ids.task3);
    kernel::task::resume( ids.task2);
    kernel::hardware::debug::print( "cleanup task - end\r\n");

    kernel::task::sleep( 20U);
    const uint32_t task0_after_stop = g_task0_pings;
    const uint32_t task3_after_stop = g_task3_pings;
    kernel::task::sleep( 40U);

    qemu_test::check( g_task0_pings == task0_after_stop, "task0 still running after terminate");
    qemu_test::check( g_task3_pings == task3_after_stop, "task3 still running after terminate");
    qemu_test::check( g_task2_loops > task2_before, "task2 did not run after resume");
    qemu_test::pass();
}

void task0( void * a_parameter)
{
    ( void) a_parameter;
    kernel::hardware::debug::print( "task 0 - start\r\n");
    while ( true)
    {
        kernel::task::sleep( 10U);
        ++g_task0_pings;
        kernel::hardware::debug::print( "task 0 - ping\r\n");
    }
}

void task1( void * a_parameter)
{
    Task_ids & ids = *reinterpret_cast< Task_ids *>( a_parameter);

    kernel::hardware::debug::print( "task 1 - start\r\n");
    kernel::hardware::debug::print( "task 1 - created new task 2 Medium\r\n");
    qemu_test::check(
        kernel::task::create( task2, kernel::task::Priority::Medium, &( ids.task2), a_parameter),
        "task 1 failed to create task 2"
    );
    g_task2_created = true;

    kernel::Handle handle = kernel::task::getCurrent();
    kernel::task::terminate( handle);
}

void task2( void * a_parameter)
{
    ( void) a_parameter;
    kernel::hardware::debug::print( "task 2 - start and block LOW\r\n");
    while ( true)
    {
        ++g_task2_loops;
        g_task2_suspended = true;
        auto handle = kernel::task::getCurrent();
        kernel::task::suspend( handle);
        g_task2_suspended = false;
    }
}

void task3( void * a_parameter)
{
    ( void) a_parameter;
    kernel::hardware::debug::print( "task 3 - start\r\n");
    while ( true)
    {
        kernel::task::sleep( 10U);
        ++g_task3_pings;
        kernel::hardware::debug::print( "task 3 - ping\r\n");
    }
}

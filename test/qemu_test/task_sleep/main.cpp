// QEMU test based on examples/task_sleep.
// Pass: all three periods elapse, faster tasks ping at least as often as slower ones.
// Fail: a task is not created, a ping is missing, or timing order is wrong.
#include <kernel.hpp>
#include "qemu_support.hpp"

volatile uint32_t g_pings[ 3]{};

void task_routine( void * a_parameter)
{
    kernel::TimeMs & timer = *reinterpret_cast< kernel::TimeMs *>( a_parameter);

    kernel::hardware::debug::print( "task - start\r\n");

    while ( true)
    {
        const kernel::TimeMs before = kernel::getTime();
        kernel::task::sleep( timer);
        qemu_test::check( kernel::getTime() - before >= timer, "sleep returned too early");

        switch ( timer)
        {
        case 20U:
            kernel::hardware::debug::print( "task 0 - ping\r\n");
            ++g_pings[ 0];
            break;
        case 40U:
            kernel::hardware::debug::print( "task 1 - ping\r\n");
            ++g_pings[ 1];
            break;
        case 60U:
            kernel::hardware::debug::print( "task 2 - ping\r\n");
            ++g_pings[ 2];
            break;
        default:
            qemu_test::fail( "unexpected sleep period");
            break;
        }

        if ( g_pings[ 2] >= 1U)
        {
            qemu_test::check( g_pings[ 0] >= 2U, "fast task did not ping enough");
            qemu_test::check( g_pings[ 1] >= 1U, "medium task did not ping");
            qemu_test::check( g_pings[ 0] >= g_pings[ 1], "ping order vs period");
            qemu_test::check( g_pings[ 1] >= g_pings[ 2], "ping order vs period");
            qemu_test::pass();
        }
    }
}

int main()
{
    static kernel::TimeMs delay_for_task0 = 20U;
    static kernel::TimeMs delay_for_task1 = 40U;
    static kernel::TimeMs delay_for_task2 = 60U;

    kernel::init();
    qemu_test::check( kernel::task::create( task_routine, kernel::task::Priority::Low, nullptr, &delay_for_task0), "create task 0");
    qemu_test::check( kernel::task::create( task_routine, kernel::task::Priority::Low, nullptr, &delay_for_task1), "create task 1");
    qemu_test::check( kernel::task::create( task_routine, kernel::task::Priority::Low, nullptr, &delay_for_task2), "create task 2");
    kernel::start();
    for( ;;);
}

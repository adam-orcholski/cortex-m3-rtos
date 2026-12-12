// QEMU test based on examples/software_timers.
// Pass: all three timers expire, wait returns ObjectSet, faster timers ping more.
// Fail: create/start fails, wait error, missing ping, or period order is wrong.
#include <kernel.hpp>
#include "qemu_support.hpp"

enum class Task
{
    Number0,
    Number1,
    Number2
};

volatile uint32_t g_pings[ 3]{};

template < Task task>
void task_routine( void * a_parameter)
{
    kernel::Handle & timer = *reinterpret_cast< kernel::Handle *>( a_parameter);

    kernel::hardware::debug::print( "task - start\r\n");
    kernel::timer::start( timer);

    while ( true)
    {
        const kernel::TimeMs before = kernel::getTime();
        const kernel::sync::WaitResult wait_result = kernel::sync::waitForSingleObject( timer, true);
        qemu_test::check( kernel::sync::WaitResult::ObjectSet == wait_result, "timer wait error");
        qemu_test::check( kernel::getTime() >= before, "time went backwards");

        switch ( task)
        {
        case Task::Number0:
            kernel::hardware::debug::print( "Task 0 - ping\r\n");
            ++g_pings[ 0];
            break;
        case Task::Number1:
            kernel::hardware::debug::print( "Task 1 - ping\r\n");
            ++g_pings[ 1];
            break;
        case Task::Number2:
            kernel::hardware::debug::print( "Task 2 - ping\r\n");
            ++g_pings[ 2];
            break;
        }

        kernel::timer::restart( timer);

        if ( g_pings[ 2] >= 1U)
        {
            qemu_test::check( g_pings[ 0] >= 2U, "fast timer did not ping enough");
            qemu_test::check( g_pings[ 1] >= 1U, "medium timer did not ping");
            qemu_test::check( g_pings[ 0] >= g_pings[ 1], "timer ping order vs period");
            qemu_test::check( g_pings[ 1] >= g_pings[ 2], "timer ping order vs period");
            qemu_test::pass();
        }
    }
}

int main()
{
    static kernel::Handle timer0{};
    static kernel::Handle timer1{};
    static kernel::Handle timer2{};

    qemu_test::check( kernel::timer::create( timer0, 20U), "create timer 0");
    qemu_test::check( kernel::timer::create( timer1, 40U), "create timer 1");
    qemu_test::check( kernel::timer::create( timer2, 60U), "create timer 2");

    kernel::init();
    qemu_test::check( kernel::task::create( task_routine< Task::Number0>, kernel::task::Priority::Low, nullptr, &timer0), "create task 0");
    qemu_test::check( kernel::task::create( task_routine< Task::Number1>, kernel::task::Priority::Low, nullptr, &timer1), "create task 1");
    qemu_test::check( kernel::task::create( task_routine< Task::Number2>, kernel::task::Priority::Low, nullptr, &timer2), "create task 2");
    kernel::start();
    for( ;;);
}

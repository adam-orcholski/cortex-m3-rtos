// QEMU test based on examples/software_timers.
// Pass: all three timers expire no earlier than their interval, wait returns ObjectSet,
//       faster timers ping more.
// Fail: create/start fails, wait error, timer expires too soon, missing ping, or period order is wrong.
#include <kernel.hpp>
#include "qemu_support.hpp"

enum class Task
{
    Number0,
    Number1,
    Number2
};

struct TimerTask
{
    kernel::Handle handle;
    kernel::TimeMs interval;
};

volatile uint32_t g_pings[ 3]{};

template < Task task>
void task_routine( void * a_parameter)
{
    TimerTask & timer_task = *reinterpret_cast< TimerTask *>( a_parameter);

    kernel::hardware::debug::print( "task - start\r\n");

    kernel::TimeMs started = kernel::getTime();
    kernel::timer::start( timer_task.handle);

    while ( true)
    {
        const kernel::sync::WaitResult wait_result = kernel::sync::waitForSingleObject( timer_task.handle, true);
        qemu_test::check( kernel::sync::WaitResult::ObjectSet == wait_result, "timer wait error");
        qemu_test::check( kernel::getTime() - started >= timer_task.interval, "timer expired too early");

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

        started = kernel::getTime();
        kernel::timer::restart( timer_task.handle);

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
    static TimerTask timer0{ {}, 20U };
    static TimerTask timer1{ {}, 40U };
    static TimerTask timer2{ {}, 60U };

    kernel::init();
    qemu_test::check( kernel::timer::create( timer0.handle, timer0.interval), "create timer 0");
    qemu_test::check( kernel::timer::create( timer1.handle, timer1.interval), "create timer 1");
    qemu_test::check( kernel::timer::create( timer2.handle, timer2.interval), "create timer 2");
    qemu_test::check( kernel::task::create( task_routine< Task::Number0>, kernel::task::Priority::Low, nullptr, &timer0), "create task 0");
    qemu_test::check( kernel::task::create( task_routine< Task::Number1>, kernel::task::Priority::Low, nullptr, &timer1), "create task 1");
    qemu_test::check( kernel::task::create( task_routine< Task::Number2>, kernel::task::Priority::Low, nullptr, &timer2), "create task 2");
    kernel::start();
    for( ;;);
}

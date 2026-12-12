// QEMU test based on examples/waitForSingleObject.
// Pass: task1 stays blocked until task0 sets the event, then wakes with ObjectSet.
// Fail: create/resume fails, wait returns without the event, or wait succeeds too early.
#include <kernel.hpp>
#include "qemu_support.hpp"

struct Events
{
    kernel::Handle event0;
};

volatile bool g_event_set{};

void task0( void * a_parameter);
void task1( void * a_parameter);

int main()
{
    static Events events;

    kernel::init();
    qemu_test::check( kernel::task::create( task0, kernel::task::Priority::Low, nullptr, &events), "create task 0");
    kernel::start();
    for( ;;);
}

void task0( void * a_parameter)
{
    Events & events = *reinterpret_cast< Events *>( a_parameter);
    kernel::Handle hTask1;

    kernel::hardware::debug::print( "task 0 - start\r\n");

    qemu_test::check(
        kernel::task::create( task1, kernel::task::Priority::Medium, &hTask1, &events, true),
        "failed to create task 1"
    );
    kernel::hardware::debug::print( "task 0 - created Medium suspended task 1\r\n");

    qemu_test::check( kernel::event::create( events.event0), "create event failed");
    kernel::hardware::debug::print( "task 0 - created event 0\r\n");
    kernel::hardware::debug::print( "task 0 - resuming task 1\r\n");
    kernel::task::resume( hTask1);

    kernel::task::sleep( 20U);
    qemu_test::check( false == g_event_set, "event already set before task0");
    kernel::hardware::debug::print( "task 0 - set event 0\r\n");
    g_event_set = true;
    kernel::event::set( events.event0);

    while ( true)
    {
        kernel::task::sleep( 50U);
    }
}

void task1( void * a_parameter)
{
    Events & events = *reinterpret_cast< Events *>( a_parameter);

    kernel::hardware::debug::print( "task 1 - start\r\n");
    kernel::hardware::debug::print( "task 1 - wait forever for event 0\r\n");

    qemu_test::check( false == g_event_set, "task1 ran after event was already set");

    kernel::sync::WaitResult waitResult = kernel::sync::waitForSingleObject( events.event0);

    qemu_test::check( true == g_event_set, "woke before event was set");
    qemu_test::check( kernel::sync::WaitResult::ObjectSet == waitResult, "task 1 - wake up failed");
    kernel::hardware::debug::print( "task 1 - wake up with object set\r\n");
    qemu_test::pass();
}

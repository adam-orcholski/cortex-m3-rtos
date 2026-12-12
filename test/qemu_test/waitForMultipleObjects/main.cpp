// QEMU test based on examples/waitForMultipleObjects.
// Pass: worker wakes only after all 6 events are set, WaitResult is ObjectSet.
// Fail: event create fails, wait errors, or worker wakes before the full set.
#include <kernel.hpp>
#include "qemu_support.hpp"

static constexpr uint32_t number_of_events = 6U;

struct Data
{
    kernel::Handle events[ number_of_events];
    volatile uint32_t set_count;
};

void order_task( void * a_parameter)
{
    Data & data = *reinterpret_cast< Data *>( a_parameter);
    kernel::hardware::debug::print( "order_task: start.\n");

    while ( true)
    {
        for ( uint32_t i = 0U; i < number_of_events; ++i)
        {
            kernel::hardware::debug::print( "order_task: set event\n");
            kernel::event::set( data.events[ i]);
            ++data.set_count;
            kernel::task::sleep( 10U);
        }
    }
}

void worker_task( void * a_parameter)
{
    Data & data = *reinterpret_cast< Data *>( a_parameter);
    kernel::hardware::debug::print( "worker_task: start.\n");
    kernel::hardware::debug::print( "worker_task: Start waiting for all events.\n");

    qemu_test::check( data.set_count < number_of_events, "events already complete before wait");

    kernel::sync::WaitResult result = kernel::sync::waitForMultipleObjects(
        data.events,
        number_of_events,
        true,
        true
    );

    qemu_test::check( kernel::sync::WaitResult::ObjectSet == result, "worker_task: Error occurred");
    qemu_test::check( data.set_count >= number_of_events, "woke before all events were set");
    kernel::hardware::debug::print( "worker_task: All objects are set.\n");
    qemu_test::pass();
}

int main()
{
    static Data data{};

    kernel::init();

    for ( uint32_t i = 0U; i < number_of_events - 1U; ++i)
    {
        qemu_test::check( kernel::event::create( data.events[ i], false), "Failed to create event");
    }

    qemu_test::check(
        kernel::event::create( data.events[ number_of_events - 1U], true),
        "Failed to create manual event"
    );

    qemu_test::check( kernel::task::create( order_task, kernel::task::Priority::Low, nullptr, &data), "create order_task");
    qemu_test::check( kernel::task::create( worker_task, kernel::task::Priority::Medium, nullptr, &data), "create worker_task");
    kernel::start();
    for( ;;);
}

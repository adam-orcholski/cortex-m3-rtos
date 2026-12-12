// QEMU test based on examples/using_interrupt.
// Pass: worker is blocked, NVIC pending EXTI9_5 runs the handler, then the event wakes the worker.
// Fail: setup fails, timeout, or the wait completes without the IRQ handler running.
#include <kernel.hpp>
#include "qemu_support.hpp"

#include <stm32f1xx.h>

volatile bool g_irq_fired{};

extern "C"
{
    void EXTI9_5_IRQHandler()
    {
        g_irq_fired = true;
        kernel::Handle sync_event;
        qemu_test::check( kernel::event::open( sync_event, "sync event"), "irq open event");
        kernel::event::set( sync_event);
    }
}

void startup_task( void * a_parameter)
{
    kernel::Handle & worker_task = *reinterpret_cast< kernel::Handle *>( a_parameter);
    kernel::Handle sync_event;

    qemu_test::check( kernel::event::create( sync_event, false, "sync event"), "create sync event");

    constexpr uint32_t exti_9_5_interrupt_number = 23U;
    kernel::hardware::interrupt::priority::set(
        exti_9_5_interrupt_number,
        kernel::hardware::interrupt::priority::Preemption::User,
        kernel::hardware::interrupt::priority::Sub::Low
    );
    kernel::hardware::interrupt::enable( exti_9_5_interrupt_number);

    kernel::task::resume( worker_task);
    kernel::task::sleep( 20U);
    qemu_test::check( false == g_irq_fired, "IRQ fired before it was pended");
    NVIC_SetPendingIRQ( EXTI9_5_IRQn);
}

void worker_task( void * a_parameter)
{
    ( void) a_parameter;
    kernel::Handle sync_event;
    qemu_test::check( kernel::event::open( sync_event, "sync event"), "worker open event");

    qemu_test::check( false == g_irq_fired, "worker ran after IRQ already fired");

    auto result = kernel::sync::waitForSingleObject( sync_event, false, 2000U);

    qemu_test::check( true == g_irq_fired, "wait completed without IRQ handler");
    qemu_test::check( kernel::sync::WaitResult::ObjectSet == result, "Wait timeout reached");
    kernel::hardware::debug::print( "Button pressed\n");
    qemu_test::pass();
}

int main()
{
    kernel::Handle worker_task_handle;

    kernel::init();
    qemu_test::check(
        kernel::task::create( startup_task, kernel::task::Priority::Low, nullptr, &worker_task_handle),
        "create startup"
    );
    qemu_test::check(
        kernel::task::create( worker_task, kernel::task::Priority::Low, &worker_task_handle, nullptr, true),
        "create worker"
    );
    kernel::start();
    for( ;;);
}

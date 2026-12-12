// QEMU test based on examples/blinky.
// Pass: four tasks each complete at least two on/off cycles.
// Fail: a task is not created, or a task never blinks.
#include <kernel.hpp>
#include "qemu_support.hpp"

volatile uint32_t g_blinks[ 4]{};

void blink_task( void * a_parameter)
{
    const uint32_t id = *reinterpret_cast< uint32_t *>( a_parameter);

    while ( true)
    {
        kernel::hardware::debug::print( "led on\r\n");
        kernel::task::sleep( 20U);
        kernel::hardware::debug::print( "led off\r\n");
        kernel::task::sleep( 20U);
        ++g_blinks[ id];

        if ( g_blinks[ 0] >= 2U && g_blinks[ 1] >= 2U
            && g_blinks[ 2] >= 2U && g_blinks[ 3] >= 2U)
        {
            qemu_test::pass();
        }
    }
}

int main()
{
    static uint32_t ids[ 4]{ 0U, 1U, 2U, 3U };

    kernel::init();
    qemu_test::check( kernel::task::create( blink_task, kernel::task::Priority::Low, nullptr, &ids[ 0]), "create led 0");
    qemu_test::check( kernel::task::create( blink_task, kernel::task::Priority::Low, nullptr, &ids[ 1]), "create led 1");
    qemu_test::check( kernel::task::create( blink_task, kernel::task::Priority::Low, nullptr, &ids[ 2]), "create led 2");
    qemu_test::check( kernel::task::create( blink_task, kernel::task::Priority::Low, nullptr, &ids[ 3]), "create led 3");
    kernel::start();
    for( ;;);
}

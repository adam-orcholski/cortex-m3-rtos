// QEMU test based on examples/serial_interrupt (named static queues, no USART on QEMU).
// Pass: producer fills the RX queue with "hello" and worker receives the full string.
// Fail: queue create/open fails, wait fails, or received bytes do not match.
#include <kernel.hpp>
#include "qemu_support.hpp"

#include <cstring>

void producer_task( void * a_parameter)
{
    ( void) a_parameter;
    kernel::Handle rx_queue{};
    qemu_test::check( kernel::static_queue::open( rx_queue, "RX queue"), "producer open RX");

    const char message[] = "hello";
    for ( size_t i = 0U; message[ i] != '\0'; ++i)
    {
        uint8_t byte = static_cast< uint8_t>( message[ i]);
        while ( false == kernel::static_queue::send( rx_queue, byte))
        {
            kernel::task::sleep( 5U);
        }
    }
    while ( true)
    {
        kernel::task::sleep( 50U);
    }
}

void worker_task( void * a_parameter)
{
    ( void) a_parameter;
    kernel::Handle rx_queue{};
    qemu_test::check( kernel::static_queue::open( rx_queue, "RX queue"), "worker open RX");

    kernel::hardware::debug::print( "Worker task started.\n");

    size_t queued = 0U;
    while ( true)
    {
        qemu_test::check( kernel::static_queue::size( rx_queue, queued), "queue size");
        if ( queued >= 5U)
        {
            break;
        }

        auto result = kernel::sync::waitForSingleObject( rx_queue, false, 2000U);
        qemu_test::check( kernel::sync::WaitResult::ObjectSet == result, "WaitForSingleObject error");
    }

    char buffer[ 16]{};
    size_t index = 0U;
    uint8_t received_byte{};

    while ( kernel::static_queue::receive( rx_queue, received_byte) && index + 1U < sizeof( buffer))
    {
        buffer[ index++] = static_cast< char>( received_byte);
        kernel::hardware::debug::putChar( static_cast< char>( received_byte));
    }
    buffer[ index] = '\0';
    kernel::hardware::debug::print( "\n");

    qemu_test::check( 5U == index, "wrong received length");
    qemu_test::check( 0 == strcmp( buffer, "hello"), "echo mismatch");
    qemu_test::pass();
}

int main()
{
    static kernel::static_queue::Buffer< uint8_t, 16> rx_buffer;
    static kernel::static_queue::Buffer< uint8_t, 16> tx_buffer;
    kernel::Handle rx_queue{};
    kernel::Handle tx_queue{};

    kernel::init();
    qemu_test::check( kernel::static_queue::create( rx_queue, rx_buffer, "RX queue"), "create RX queue");
    qemu_test::check( kernel::static_queue::create( tx_queue, tx_buffer, "TX queue"), "create TX queue");
    qemu_test::check( kernel::task::create( worker_task, kernel::task::Priority::Medium), "create worker");
    qemu_test::check( kernel::task::create( producer_task, kernel::task::Priority::Low), "create producer");
    kernel::start();
    for( ;;);
}

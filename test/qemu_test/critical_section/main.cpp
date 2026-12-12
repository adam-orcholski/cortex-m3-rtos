// QEMU test based on examples/critical_section.
// Pass: two tasks print a uniformly cased buffer at least 6 times.
// Fail: CS init fails, or the shared buffer is torn (mixed case).
#include <kernel.hpp>
#include "qemu_support.hpp"

#include <cctype>
#include <cstring>

constexpr size_t MAX{ 32U};

struct SharedData
{
    kernel::critical_section::Context cs_context;
    char        text[ MAX];
    size_t      size;
    uint32_t    prints;
};

void changeCaseSize( SharedData & a_shared_data)
{
    for ( size_t i = 0U; i < a_shared_data.size; ++i)
    {
        if ( isupper( a_shared_data.text[ i]))
        {
            a_shared_data.text[ i] = static_cast< char>( tolower( a_shared_data.text[ i]));
        }
        else if ( islower( a_shared_data.text[ i]))
        {
            a_shared_data.text[ i] = static_cast< char>( toupper( a_shared_data.text[ i]));
        }
    }
}

bool bufferIsUniform( const SharedData & a_shared_data)
{
    char first = '\0';
    for ( size_t i = 0U; i < a_shared_data.size; ++i)
    {
        const char c = a_shared_data.text[ i];
        if ( 0 == isalpha( static_cast< unsigned char>( c)))
        {
            continue;
        }
        if ( '\0' == first)
        {
            first = c;
            continue;
        }
        if ( isupper( static_cast< unsigned char>( first)) != isupper( static_cast< unsigned char>( c)))
        {
            return false;
        }
    }
    return true;
}

void worker_task( void * a_parameter)
{
    SharedData & shared_data = *reinterpret_cast< SharedData *>( a_parameter);

    while ( true)
    {
        kernel::critical_section::enter( shared_data.cs_context);
        changeCaseSize( shared_data);
        qemu_test::check( bufferIsUniform( shared_data), "torn shared buffer");
        kernel::hardware::debug::print( shared_data.text);
        ++shared_data.prints;
        const uint32_t done = shared_data.prints;
        kernel::critical_section::leave( shared_data.cs_context);

        if ( done >= 6U)
        {
            qemu_test::pass();
        }
        kernel::task::sleep( 10U);
    }
}

int main()
{
    static SharedData shared_data{};
    strcpy( shared_data.text, "aaaa\n");
    shared_data.size = 5U;

    kernel::init();
    qemu_test::check(
        kernel::critical_section::init( shared_data.cs_context, 100U),
        "failed to create critical section"
    );
    qemu_test::check( kernel::task::create( worker_task, kernel::task::Priority::Medium, nullptr, &shared_data), "create worker 0");
    qemu_test::check( kernel::task::create( worker_task, kernel::task::Priority::Medium, nullptr, &shared_data), "create worker 1");
    kernel::start();
    for( ;;);
}

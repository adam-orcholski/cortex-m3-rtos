#pragma once

#include "kernel.hpp"

namespace qemu_test
{
    inline void exit( int a_code)
    {
        struct Args
        {
            uint32_t reason;
            uint32_t code;
        };

        Args args{ 0x20026U, static_cast< uint32_t>( a_code) };
        register int r0 asm( "r0") = 0x18;
        register Args * r1 asm( "r1") = &args;
        __asm volatile( "bkpt 0xAB" : : "r"( r0), "r"( r1) : "memory");

        for( ;;);
    }

    inline void pass()
    {
        kernel::hardware::debug::print( "QEMU_TEST_PASS\r\n");
        exit( 0);
    }

    inline void fail( const char * a_reason)
    {
        kernel::hardware::debug::print( "QEMU_TEST_FAIL: ");
        kernel::hardware::debug::print( a_reason);
        kernel::hardware::debug::print( "\r\n");
        exit( 1);
    }

    inline void check( bool a_condition, const char * a_reason)
    {
        if ( false == a_condition)
        {
            fail( a_reason);
        }
    }
}

#pragma once

// Host-only helpers compiled into rtos_kernel_host with RTOS_UNIT_TEST.
namespace kernel::test
{
    void reset();
    bool tick();
}

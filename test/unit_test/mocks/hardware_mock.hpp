#pragma once

#include "hardware/hardware.hpp"
#include "CppUTestExt/MockSupport.h"

// Host mock of hardware.hpp. Linked instead of source/hardware/armv7m/hardware.cpp.
namespace mocks::hardware
{
    inline MockSupport & support()
    {
        return mock("hardware");
    }
}

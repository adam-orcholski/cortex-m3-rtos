#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::memory_buffer
{
    inline MockSupport & support()
    {
        return mock("memory_buffer");
    }
}

#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::memory
{
    inline MockSupport & support()
    {
        return mock("memory");
    }
}

#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::kernel
{
    inline MockSupport & support()
    {
        return mock("kernel");
    }
}

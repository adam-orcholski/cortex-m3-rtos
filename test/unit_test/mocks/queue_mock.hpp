#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::queue
{
    inline MockSupport & support()
    {
        return mock("queue");
    }
}

#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::scheduler
{
    inline MockSupport & support()
    {
        return mock("scheduler");
    }
}

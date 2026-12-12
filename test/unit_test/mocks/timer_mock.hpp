#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::timer
{
    inline MockSupport & support()
    {
        return mock("timer");
    }
}

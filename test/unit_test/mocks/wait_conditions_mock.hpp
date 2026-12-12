#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::wait_conditions
{
    inline MockSupport & support()
    {
        return mock("wait_conditions");
    }
}

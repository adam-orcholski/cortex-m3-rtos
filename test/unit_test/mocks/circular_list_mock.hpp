#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::circular_list
{
    inline MockSupport & support()
    {
        return mock("circular_list");
    }
}

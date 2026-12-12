#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::wait_list
{
    inline MockSupport & support()
    {
        return mock("wait_list");
    }
}

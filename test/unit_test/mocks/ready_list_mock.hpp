#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::ready_list
{
    inline MockSupport & support()
    {
        return mock("ready_list");
    }
}

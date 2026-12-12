#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::system_timer
{
    inline MockSupport & support()
    {
        return mock("system_timer");
    }
}

#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::config
{
    inline MockSupport & support()
    {
        return mock("config");
    }
}

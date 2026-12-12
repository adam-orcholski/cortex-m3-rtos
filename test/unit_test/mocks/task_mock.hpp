#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::task
{
    inline MockSupport & support()
    {
        return mock("task");
    }
}

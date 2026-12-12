#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::lock
{
    inline MockSupport & support()
    {
        return mock("lock");
    }
}

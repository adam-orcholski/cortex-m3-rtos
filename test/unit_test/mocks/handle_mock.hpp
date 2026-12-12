#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::handle
{
    inline MockSupport & support()
    {
        return mock("handle");
    }
}

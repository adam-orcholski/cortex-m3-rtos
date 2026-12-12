#pragma once

#include "CppUTestExt/MockSupport.h"

namespace mocks::event
{
    inline MockSupport & support()
    {
        return mock("event");
    }
}

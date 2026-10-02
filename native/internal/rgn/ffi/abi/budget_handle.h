#pragma once
#include <rgn/framework/memory/retained_memory_budget.h>

#include <memory>

struct RgnRetainedBudget {
    std::shared_ptr<rgn::RetainedMemoryBudget> value;
};

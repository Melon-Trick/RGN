#pragma once
#include <beyond_the_stars/navigation/foundation/memory/retained_memory_budget.h>

#include <memory>

struct BtsRetainedBudget {
    std::shared_ptr<beyond_the_stars::RetainedMemoryBudget> value;
};

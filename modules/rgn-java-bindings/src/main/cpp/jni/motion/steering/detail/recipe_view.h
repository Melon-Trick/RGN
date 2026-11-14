// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../values.h"
#include "../../../support/query_context.h"

namespace rgn_java::jni::steering {
// One stack-local role over the existing QueryScope. Choice and following
// callbacks share its checked identity, lazy copy and latched refusal.
struct RecipeView {
    QueryScope& scope;
    const rgn::SteeringRecipe& recipe;
    Reader& reader;
    rgn::SteeringStatus issue{rgn::SteeringStatus::ready};
    bool copied{};
    RecipeView(QueryScope&, const rgn::SteeringRecipe&, Reader&);
    ~RecipeView();
    RecipeView(const RecipeView&) = delete;
    RecipeView& operator=(const RecipeView&) = delete;
};
}

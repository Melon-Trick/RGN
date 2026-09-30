#pragma once
#include <bts_editor/viewport/selection.h>
namespace bts_editor::selection {
int pickActor(const SelectionContext& context, Vec3 origin, Vec3 direction, float limit);
void inspect(SelectionContext& context, const PointerInput& input, float limit);
void drag(SelectionContext& context, const PointerInput& input);
void select(SelectionContext& context, const PointerInput& input, int actorIndex, bool right);
void placeAgent(SelectionContext& context, Vec3 point);
void placeTarget(SelectionContext& context, Vec3 point);
} // namespace bts_editor::selection

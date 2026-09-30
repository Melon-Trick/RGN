#pragma once
#include <bts_editor/viewport/selection.h>
namespace bts_editor::selection {
int pickActor(const Application& app, Vec3 origin, Vec3 direction, float limit);
void inspect(Application& app, const PointerInput& input, float limit);
void drag(Application& app, const PointerInput& input);
void select(Application& app, const PointerInput& input, int actorIndex, bool right);
void placeAgent(Application& app, Vec3 point);
void placeTarget(Application& app, Vec3 point);
} // namespace bts_editor::selection

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <bts_editor/scene/document.h>
#include <bts_editor/geometry/scene_object.h>

namespace bts_editor {
void Document::setScene(std::vector<Triangle> base,
                        std::vector<SceneObject> objects,
                        bool checkpoint) {
    if (base.empty() || base.size() > 2'000'000 || objects.size() > 4096)
        throw std::runtime_error("Budget de scene depasse");
    auto geometry = base;
    std::vector<int> owners(base.size(), -1);
    for (std::size_t i = 0; i < objects.size(); ++i) {
        const auto mesh = objectGeometry(objects[i]);
        if (geometry.size() + mesh.size() > 2'000'000)
            throw std::runtime_error("Budget de triangles depasse");
        geometry.insert(geometry.end(), mesh.begin(), mesh.end());
        owners.insert(owners.end(), mesh.size(), static_cast<int>(i));
    }
    for (const auto& t : geometry)
        if (!t.a.finite() || !t.b.finite() || !t.c.finite())
            throw std::runtime_error("Coordonnees non finies");
    if (checkpoint) {
        std::size_t count = base_.size();
        for (const auto& state : undo_)
            count += state.triangles.size();
        while (!undo_.empty() && (undo_.size() >= 8 || count > 2'000'000)) {
            count -= undo_.front().triangles.size();
            undo_.erase(undo_.begin());
        }
        if (!base_.empty())
            undo_.push_back({base_, objects_, importedBounds});
        redo_.clear();
    }
    base_ = std::move(base);
    objects_ = std::move(objects);
    triangles = std::move(geometry);
    owners_ = std::move(owners);
    importedBounds.reset();
    ++revision;
}
void Document::addObject(SceneObject object) {
    auto changed = objects_;
    changed.push_back(std::move(object));
    setScene(base_, std::move(changed));
}
void Document::updateObject(std::size_t index, SceneObject object, bool checkpoint) {
    auto changed = objects_;
    changed.at(index) = std::move(object);
    setScene(base_, std::move(changed), checkpoint);
}
void Document::removeObject(std::size_t index) {
    if (index >= objects_.size())
        throw std::out_of_range("Objet absent");
    auto changed = objects_;
    changed.erase(changed.begin() + static_cast<std::ptrdiff_t>(index));
    setScene(base_, std::move(changed));
}
bool Document::restore(std::vector<GeometryState>& from, std::vector<GeometryState>& to) {
    if (from.empty())
        return false;
    auto target = from.back();
    GeometryState current{base_, objects_, importedBounds};
    to.reserve(to.size() + 1);
    setScene(std::move(target.triangles), std::move(target.objects), false);
    importedBounds = target.bounds;
    from.pop_back();
    to.push_back(std::move(current));
    return true;
}
bool Document::undo() {
    return restore(undo_, redo_);
}
bool Document::redo() {
    return restore(redo_, undo_);
}
} // namespace bts_editor

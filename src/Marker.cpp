#include "Marker.h"

namespace Blink {
void MarkerNodeDeleter::operator()(RE::NiAVObject* node) const
{
    // No parent: the game has already taken the node out of its scene, so there is nothing to detach.
    if (node->parent) {
        node->parent->DetachChild(node);
    }
    node->DecRefCount();
}

RE::NiNode* MarkerData::PlayerScene()
{
    auto player = RE::PlayerCharacter::GetSingleton();
    auto node   = player ? player->Get3D() : nullptr;
    return node ? node->parent : nullptr;
}

bool MarkerData::IsIn(const RE::NiNode* scene) const
{
    return scene && object->parent == scene;
}

void MarkerData::UpdateFade(float diff)
{
    if (diff <= 0.0f || currentFade == wantFade) {
        return;
    }

    if (currentFade < wantFade) {
        float time = fadeInTime;
        if (time <= 0.0f) {
            currentFade = wantFade;
            return;
        }

        float change = diff / time;
        currentFade += change;
        if (currentFade > wantFade) {
            currentFade = wantFade;
        }
    } else {
        float time = fadeOutTime;
        if (time <= 0.0f) {
            currentFade = wantFade;
            return;
        }
        float change = diff / time;
        currentFade -= change;
        if (currentFade < wantFade) {
            currentFade = wantFade;
        }
    }
}

void MarkerData::SetCurrentFade(float now)
{
    auto m = object->AsFadeNode();
    if (m) {
        m->GetRuntimeData().currentFade = now;
        m->GetRuntimeData().unk140      = now;
    }
}

std::optional<MarkerData> MarkerData::Create(const std::string& markerNif, float markerScale, float fadeInTime, float fadeOutTime)
{
    auto scene = PlayerScene();
    if (!scene) {
        return std::nullopt;
    }

    RE::NiPointer<RE::NiNode> loadedModel;
    constexpr RE::BSModelDB::DBTraits::ArgsType args {};

    if (const auto error = RE::BSModelDB::Demand(markerNif.c_str(), loadedModel, args); error != RE::BSResource::ErrorCode::kNone) {
        logger::warn("Failed to load marker model: {} [{}]", markerNif, static_cast<int>(error));
        return std::nullopt;
    }
    if (!loadedModel) {
        return std::nullopt;
    }

    // The loaded node is cached and shared with the game: the marker moves, scales and fades its own copy.
    auto clone = loadedModel->Clone();
    if (!clone) {
        logger::warn("Failed to clone marker model: {}", markerNif);
        return std::nullopt;
    }
    clone->IncRefCount();

    MarkerData marker;
    marker.object.reset(clone);
    marker.fadeInTime  = fadeInTime;
    marker.fadeOutTime = fadeOutTime;
    clone->local.scale = markerScale;
    marker.SetCurrentFade(marker.currentFade);
    scene->AttachChild(clone);
    return marker;
}

void MarkerData::UpdateObject(float totalTime)
{
    RE::NiUpdateData updateData;
    updateData.time  = totalTime;
    updateData.flags = totalTime > 0.0f ? RE::NiUpdateData::Flag::kDirty : RE::NiUpdateData::Flag::kNone;

    object->Update(updateData);
}

bool MarkerData::Update(float diff, float totalTime, const RE::NiNode* scene)
{
    if (!IsIn(scene)) {
        return false;
    }

    if (fadingOut) {
        wantFade = 0.0f;
    }

    UpdateFade(diff);
    SetCurrentFade(currentFade);

    if (fadingOut && currentFade > 0.0f) {
        UpdateObject(totalTime);
    }

    return !fadingOut || currentFade > 0.0f;
}
}

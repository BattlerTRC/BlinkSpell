#pragma once

namespace Blink {

// Takes a marker node out of whatever node holds it, then drops the plugin's reference.
struct MarkerNodeDeleter {
    void operator()(RE::NiAVObject* node) const;
};

// A marker has a node of its own, attached to the player's scene: creating it
// attaches the node and destroying it detaches it.
class MarkerData {
  public:
    // The node the player's 3D hangs from, or nullptr while the player is in no scene.
    static RE::NiNode* PlayerScene();
    // A marker attached to the player's scene, or nothing when there is no scene
    // or the model cannot be loaded and copied.
    static std::optional<MarkerData> Create(const std::string& markerNif, float markerScale, float fadeInTime, float fadeOutTime);

    std::unique_ptr<RE::NiAVObject, MarkerNodeDeleter> object;
    float fadeInTime;
    float fadeOutTime;
    float currentFade  = 0.0f;
    float wantFade     = 1.0f;
    bool fadingOut     = false;

    // True while the node is a child of scene.
    bool IsIn(const RE::NiNode* scene) const;
    void UpdateFade(float diff);
    void SetCurrentFade(float now);
    void UpdateObject(float totalTime);
    // Advances the fade. False once the marker must be destroyed: faded out, or no longer in scene.
    bool Update(float diff, float totalTime, const RE::NiNode* scene);

  private:
    MarkerData() = default;
};
}

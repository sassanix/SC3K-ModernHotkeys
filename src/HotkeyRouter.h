#pragma once

#include "ActionDefs.h"
#include "KeyBinding.h"
#include "PluginSettings.h"

#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>

namespace sc3k::hotkeys
{

// Platform-independent callback that executes a resolved concrete ActionId inside SC3KU.
using ActionDispatcher = std::function<bool(ActionId concreteAction, const std::string& feedbackHint)>;

// Stateful input router: maps key/mouse events to actions, manages smart multi-tier tool
// cycling, suppresses paired WM_CHAR/WM_KEYUP events so SC3K's stock accelerators never
// double-fire, and implements optional quick-right-click tool cancellation.
class HotkeyRouter
{
public:
    void Configure(const PluginSettings& settings);
    void SetDispatcher(ActionDispatcher dispatcher);
    void ResetState();

    // Handles keydown/syskeydown; returns true if the event was consumed (caller sets hookData->handled = TRUE).
    bool HandleKeyDown(uint32_t vk, uint8_t mods, bool isRepeat, uint64_t nowMs);
    bool HandleKeyUp(uint32_t vk);
    bool HandleChar(uint64_t nowMs);

    // Mouse4 / Mouse5 press
    bool HandleMouseXButtonDown(uint32_t mouseVk, uint8_t mods, uint64_t nowMs);

    // Optional quick right-click cancel-tool tracking (never consumes right-drag scrolling!)
    void HandleRightButtonDown(int32_t x, int32_t y, uint64_t nowMs);
    bool HandleRightButtonUp(int32_t x, int32_t y, uint64_t nowMs);

    const std::map<KeyCombo, ActionId>& ActiveBindings() const { return effectiveBindings_; }
    std::string FormatActiveBindingsSummary() const;

private:
    ActionId ResolveCycledAction(ActionId action, uint64_t nowMs);

    PluginSettings settings_;
    std::map<KeyCombo, ActionId> effectiveBindings_;
    ActionDispatcher dispatcher_;

    // Keys currently suppressed so paired WM_CHAR / WM_KEYUP won't leak to SC3K's built-in handler.
    std::set<uint32_t> suppressedKeys_;
    uint64_t lastSuppressedKeyDownMs_ = 0;

    // Cycle state
    ActionId lastCycleAction_ = ActionId::None;
    size_t lastCycleIndex_ = 0;
    uint64_t lastCycleTimeMs_ = 0;

    // Quick right-click tracking
    bool rightButtonTracking_ = false;
    int32_t rightDownX_ = 0;
    int32_t rightDownY_ = 0;
    uint64_t rightDownTimeMs_ = 0;
};

} // namespace sc3k::hotkeys

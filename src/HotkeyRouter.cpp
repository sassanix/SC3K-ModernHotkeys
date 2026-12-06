#include "HotkeyRouter.h"

#include <cmath>
#include <cstdlib>
#include <sstream>

namespace sc3k::hotkeys
{

void HotkeyRouter::Configure(const PluginSettings& settings)
{
    settings_ = settings;
    effectiveBindings_ = settings_.BuildEffectiveBindings();
    ResetState();
}

void HotkeyRouter::SetDispatcher(ActionDispatcher dispatcher)
{
    dispatcher_ = std::move(dispatcher);
}

void HotkeyRouter::ResetState()
{
    suppressedKeys_.clear();
    lastSuppressedKeyDownMs_ = 0;
    lastCycleAction_ = ActionId::None;
    lastCycleIndex_ = 0;
    lastCycleTimeMs_ = 0;
    rightButtonTracking_ = false;
}

ActionId HotkeyRouter::ResolveCycledAction(ActionId action, uint64_t nowMs)
{
    const auto seq = GetCycleSequence(action);
    if (seq.empty())
    {
        // Picking any non-cycle tool resets cycling memory so next tap starts cleanly at tier 1.
        if (action != ActionId::Block && action != ActionId::None)
        {
            lastCycleAction_ = ActionId::None;
            lastCycleIndex_ = 0;
        }
        return action;
    }

    const bool timedOut = (settings_.cycleResetMs > 0) &&
                          (lastCycleTimeMs_ != 0) &&
                          (nowMs - lastCycleTimeMs_ > static_cast<uint64_t>(settings_.cycleResetMs));

    if (lastCycleAction_ == action && !timedOut)
    {
        lastCycleIndex_ = (lastCycleIndex_ + 1) % seq.size();
    }
    else
    {
        lastCycleAction_ = action;
        lastCycleIndex_ = 0;
    }

    lastCycleTimeMs_ = nowMs;
    return seq[lastCycleIndex_];
}

bool HotkeyRouter::HandleKeyDown(uint32_t vk, uint8_t mods, bool isRepeat, uint64_t nowMs)
{
    if (!settings_.enabled)
    {
        return false;
    }

    // Never intercept SC3K's cheat box chord (Ctrl+Alt+Shift+C)
    if (vk == 'C' && (mods & kModCtrl) && (mods & kModAlt) && (mods & kModShift))
    {
        return false;
    }

    const KeyCombo combo{ vk, mods };
    const auto it = effectiveBindings_.find(combo);
    if (it == effectiveBindings_.end())
    {
        return false;
    }

    const ActionId action = it->second;
    if (action == ActionId::None)
    {
        return false;
    }

    suppressedKeys_.insert(vk);
    lastSuppressedKeyDownMs_ = nowMs;

    if (action == ActionId::Block)
    {
        return true;
    }

    // Ignore OS key auto-repeat for toggles/tools so holding a key doesn't rapidly flip pause/tools
    if (isRepeat)
    {
        return true;
    }

    const ActionId concrete = ResolveCycledAction(action, nowMs);
    if (dispatcher_)
    {
        const bool isCycle = !GetCycleSequence(action).empty();
        const bool isSpeed = (concrete == ActionId::PauseToggle ||
                              concrete == ActionId::SpeedPause ||
                              concrete == ActionId::SpeedTurtle ||
                              concrete == ActionId::SpeedLlama ||
                              concrete == ActionId::SpeedCheetah ||
                              concrete == ActionId::SpeedSwallow ||
                              concrete == ActionId::ViewSurface ||
                              concrete == ActionId::ViewPipes ||
                              concrete == ActionId::ViewSubway ||
                              concrete == ActionId::ViewCycleUnderground);
        const std::string hint = (settings_.tickerFeedback && (isCycle || isSpeed))
            ? ActionToLabel(concrete)
            : std::string();
        dispatcher_(concrete, hint);
    }
    return true;
}

bool HotkeyRouter::HandleKeyUp(uint32_t vk)
{
    const auto it = suppressedKeys_.find(vk);
    if (it == suppressedKeys_.end())
    {
        return false;
    }
    suppressedKeys_.erase(it);
    return true;
}

bool HotkeyRouter::HandleChar(uint64_t nowMs)
{
    // Paired WM_CHAR arrives immediately after WM_KEYDOWN on the same message pump cycle.
    if (!suppressedKeys_.empty() && nowMs >= lastSuppressedKeyDownMs_ && (nowMs - lastSuppressedKeyDownMs_) <= 60)
    {
        return true;
    }
    return false;
}

bool HotkeyRouter::HandleMouseXButtonDown(uint32_t mouseVk, uint8_t mods, uint64_t nowMs)
{
    if (!settings_.enabled)
    {
        return false;
    }

    const KeyCombo combo{ mouseVk, mods };
    auto it = effectiveBindings_.find(combo);
    if (it == effectiveBindings_.end() && mods != kModNone)
    {
        // Also allow unbound modifier + Mouse4/5 to fall back to unmodified Mouse4/5 binding
        it = effectiveBindings_.find(KeyCombo{ mouseVk, kModNone });
    }
    if (it == effectiveBindings_.end() || it->second == ActionId::None)
    {
        return false;
    }

    const ActionId action = it->second;
    if (action == ActionId::Block)
    {
        return true;
    }

    const ActionId concrete = ResolveCycledAction(action, nowMs);
    if (dispatcher_)
    {
        dispatcher_(concrete, settings_.tickerFeedback ? ActionToLabel(concrete) : std::string());
    }
    return true;
}

void HotkeyRouter::HandleRightButtonDown(int32_t x, int32_t y, uint64_t nowMs)
{
    if (!settings_.enabled || !settings_.rightClickCancelsTool)
    {
        rightButtonTracking_ = false;
        return;
    }
    rightButtonTracking_ = true;
    rightDownX_ = x;
    rightDownY_ = y;
    rightDownTimeMs_ = nowMs;
}

bool HotkeyRouter::HandleRightButtonUp(int32_t x, int32_t y, uint64_t nowMs)
{
    if (!rightButtonTracking_)
    {
        return false;
    }
    rightButtonTracking_ = false;

    const int32_t dx = std::abs(x - rightDownX_);
    const int32_t dy = std::abs(y - rightDownY_);
    const uint64_t heldMs = (nowMs >= rightDownTimeMs_) ? (nowMs - rightDownTimeMs_) : 0;

    // Only treat as cancel-tool if cursor barely moved and it was a quick click (< 350 ms).
    if (dx <= settings_.rightClickDragThresholdPx &&
        dy <= settings_.rightClickDragThresholdPx &&
        heldMs <= 350)
    {
        lastCycleAction_ = ActionId::None;
        lastCycleIndex_ = 0;
        if (dispatcher_)
        {
            dispatcher_(ActionId::CancelTool, {});
        }
        return true;
    }
    return false;
}

std::string HotkeyRouter::FormatActiveBindingsSummary() const
{
    std::ostringstream ss;
    ss << "Enabled: " << (settings_.enabled ? "Yes" : "No")
       << "  |  Preset: " << PluginSettings::PresetToString(settings_.preset)
       << "  |  Block F12: " << (settings_.blockF12Toolbar ? "Yes" : "No")
       << "  |  Right-Click Cancel: " << (settings_.rightClickCancelsTool ? "Yes" : "No") << "\n\n";

    if (effectiveBindings_.empty())
    {
        ss << "(No custom bindings active — pure stock SC3K hotkeys.)";
        return ss.str();
    }

    for (const auto& [combo, action] : effectiveBindings_)
    {
        ss << "  " << combo.ToString() << "  ->  " << ActionToLabel(action) << "\n";
    }
    return ss.str();
}

} // namespace sc3k::hotkeys

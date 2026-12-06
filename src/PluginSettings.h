#pragma once

#include "ActionDefs.h"
#include "KeyBinding.h"

#include <filesystem>
#include <map>
#include <string>
#include <string_view>

namespace sc3k::hotkeys
{

enum class HotkeyPreset
{
    Modern,
    WasdMinimal,
    Classic,
};

enum class LogLevel
{
    Off,
    Normal,
    Verbose,
};

struct PluginSettings
{
    bool enabled = true;
    HotkeyPreset preset = HotkeyPreset::Modern;
    bool blockF12Toolbar = true;
    bool rightClickCancelsTool = false;
    int rightClickDragThresholdPx = 5;
    bool tickerFeedback = true;
    int cycleResetMs = 0;
    LogLevel logLevel = LogLevel::Normal;

    // Explicit user overrides from [bindings] in INI (ActionId::None removes a preset binding).
    std::map<KeyCombo, ActionId> customBindings;

    // Computes effective bindings = PresetBindings(preset) + blockF12Toolbar + customBindings overrides.
    std::map<KeyCombo, ActionId> BuildEffectiveBindings() const;

    bool Load(const std::filesystem::path& filePath);
    bool Save(const std::filesystem::path& filePath) const;

    static std::map<KeyCombo, ActionId> GetPresetBindings(HotkeyPreset preset);
    static std::string PresetToString(HotkeyPreset preset);
    static bool ParsePreset(std::string_view text, HotkeyPreset& outPreset);
};

} // namespace sc3k::hotkeys

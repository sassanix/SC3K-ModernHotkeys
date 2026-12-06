#include "PluginSettings.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>

namespace sc3k::hotkeys
{

namespace
{

std::string Trim(std::string_view sv)
{
    const size_t first = sv.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos)
    {
        return {};
    }
    const size_t last = sv.find_last_not_of(" \t\r\n");
    return std::string(sv.substr(first, last - first + 1));
}

std::string ToLower(std::string_view sv)
{
    std::string out(sv);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

std::string StripInlineComment(std::string_view sv)
{
    for (size_t i = 0; i < sv.size(); ++i)
    {
        if ((sv[i] == '#' || sv[i] == ';') && (i == 0 || sv[i - 1] == ' ' || sv[i - 1] == '\t'))
        {
            return Trim(sv.substr(0, i));
        }
    }
    return Trim(sv);
}

bool ParseBool(std::string_view val, bool fallback)
{
    const std::string lower = ToLower(Trim(val));
    if (lower == "1" || lower == "true" || lower == "yes" || lower == "on") return true;
    if (lower == "0" || lower == "false" || lower == "no" || lower == "off") return false;
    return fallback;
}

int ParseInt(std::string_view val, int fallback, int minVal, int maxVal)
{
    const std::string s = Trim(val);
    if (s.empty()) return fallback;
    char* end = nullptr;
    const long v = std::strtol(s.c_str(), &end, 10);
    if (end != s.c_str() + s.size()) return fallback;
    return std::clamp(static_cast<int>(v), minVal, maxVal);
}

const char* BoolStr(bool v) { return v ? "true" : "false"; }

const char* LogLevelToString(LogLevel l)
{
    switch (l)
    {
    case LogLevel::Off: return "off";
    case LogLevel::Verbose: return "verbose";
    case LogLevel::Normal:
    default: return "normal";
    }
}

LogLevel ParseLogLevel(std::string_view s)
{
    const std::string lower = ToLower(Trim(s));
    if (lower == "off" || lower == "none" || lower == "0") return LogLevel::Off;
    if (lower == "verbose" || lower == "debug" || lower == "2") return LogLevel::Verbose;
    return LogLevel::Normal;
}

} // namespace

std::string PluginSettings::PresetToString(HotkeyPreset preset)
{
    switch (preset)
    {
    case HotkeyPreset::Modern: return "modern";
    case HotkeyPreset::WasdMinimal: return "wasd_minimal";
    case HotkeyPreset::Classic: return "classic";
    default: return "modern";
    }
}

bool PluginSettings::ParsePreset(std::string_view text, HotkeyPreset& outPreset)
{
    const std::string lower = ToLower(Trim(text));
    if (lower == "modern" || lower == "default" || lower == "full")
    {
        outPreset = HotkeyPreset::Modern;
        return true;
    }
    if (lower == "wasd_minimal" || lower == "minimal" || lower == "wasd")
    {
        outPreset = HotkeyPreset::WasdMinimal;
        return true;
    }
    if (lower == "classic" || lower == "stock" || lower == "none")
    {
        outPreset = HotkeyPreset::Classic;
        return true;
    }
    return false;
}

std::map<KeyCombo, ActionId> PluginSettings::GetPresetBindings(HotkeyPreset preset)
{
    std::map<KeyCombo, ActionId> m;
    auto bind = [&](const char* keyStr, ActionId action) {
        KeyCombo combo;
        if (KeyCombo::Parse(keyStr, combo))
        {
            m[combo] = action;
        }
    };

    if (preset == HotkeyPreset::Classic)
    {
        return m;
    }

    // Both `wasd_minimal` and `modern` restore R/C/I zoning (lost to SC3K-ModernCamera WASD/QE)
    // and protect F5 from accidentally launching "Start New City".
    bind("Z", ActionId::CycleResidential);
    bind("X", ActionId::CycleCommercial);
    bind("C", ActionId::CycleIndustrial);
    bind("Shift+Z", ActionId::ZoneResHigh);
    bind("Shift+X", ActionId::ZoneComHigh);
    bind("Shift+C", ActionId::ZoneIndHigh);
    bind("F5", ActionId::SaveCity);

    if (preset == HotkeyPreset::WasdMinimal)
    {
        return m;
    }

    // `modern` adds modern speed/pause controls, underground view cycling, UI toggle off F12,
    // City Home camera key, and Mouse4/Mouse5 thumb button controls.
    bind("Space", ActionId::PauseToggle);
    bind("1", ActionId::SpeedTurtle);
    bind("2", ActionId::SpeedLlama);
    bind("3", ActionId::SpeedCheetah);
    bind("4", ActionId::SpeedSwallow);
    bind("5", ActionId::SpeedPause);
    bind("Tab", ActionId::ViewCycleUnderground);
    bind("Shift+Tab", ActionId::ViewSurface);
    bind("Backtick", ActionId::ViewPipes);
    bind("Shift+Backtick", ActionId::ViewSubway);
    bind("Home", ActionId::CameraGoHome);
    bind("F11", ActionId::ToggleUi);
    bind("Mouse4", ActionId::CancelTool);
    bind("Mouse5", ActionId::Demolish);

    return m;
}

std::map<KeyCombo, ActionId> PluginSettings::BuildEffectiveBindings() const
{
    std::map<KeyCombo, ActionId> effective = GetPresetBindings(preset);

    if (blockF12Toolbar)
    {
        KeyCombo f12{ KeyCode::kF12, kModNone };
        effective[f12] = ActionId::Block;
    }

    for (const auto& [combo, action] : customBindings)
    {
        if (action == ActionId::None)
        {
            effective.erase(combo);
        }
        else
        {
            effective[combo] = action;
        }
    }

    return effective;
}

bool PluginSettings::Load(const std::filesystem::path& filePath)
{
    std::ifstream in(filePath);
    if (!in.is_open())
    {
        return false;
    }

    customBindings.clear();
    std::string section;
    std::string line;
    while (std::getline(in, line))
    {
        if (line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF)
        {
            line.erase(0, 3);
        }

        const std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#' || trimmed[0] == ';')
        {
            continue;
        }
        if (trimmed.front() == '[' && trimmed.back() == ']')
        {
            section = ToLower(Trim(trimmed.substr(1, trimmed.size() - 2)));
            continue;
        }

        const size_t eq = trimmed.find('=');
        if (eq == std::string::npos)
        {
            continue;
        }
        const std::string rawKey = Trim(trimmed.substr(0, eq));
        const std::string key = ToLower(rawKey);
        const std::string val = StripInlineComment(trimmed.substr(eq + 1));

        if (section == "general")
        {
            if (key == "enabled") { enabled = ParseBool(val, enabled); }
            else if (key == "preset") { HotkeyPreset p = preset; if (ParsePreset(val, p)) preset = p; }
            else if (key == "block_f12_toolbar") { blockF12Toolbar = ParseBool(val, blockF12Toolbar); }
            else if (key == "right_click_cancels_tool") { rightClickCancelsTool = ParseBool(val, rightClickCancelsTool); }
            else if (key == "right_click_drag_threshold_px") { rightClickDragThresholdPx = ParseInt(val, rightClickDragThresholdPx, 1, 40); }
            else if (key == "ticker_feedback") { tickerFeedback = ParseBool(val, tickerFeedback); }
            else if (key == "cycle_reset_ms") { cycleResetMs = ParseInt(val, cycleResetMs, 0, 60000); }
            else if (key == "log_level") { logLevel = ParseLogLevel(val); }
        }
        else if (section == "bindings")
        {
            KeyCombo combo;
            ActionId action = ActionId::None;
            if (KeyCombo::Parse(rawKey, combo) && ParseActionName(val, action))
            {
                customBindings[combo] = action;
            }
        }
    }

    return true;
}

bool PluginSettings::Save(const std::filesystem::path& filePath) const
{
    std::error_code ec;
    if (filePath.has_parent_path())
    {
        std::filesystem::create_directories(filePath.parent_path(), ec);
    }

    std::ofstream out(filePath, std::ios::trunc);
    if (!out.is_open())
    {
        return false;
    }

    out << "# SC3K-ModernHotkeys Configuration\n"
        << "# Edit this file or use Ctrl+Alt+Shift+C in-game commands (HotkeysHelp).\n\n"
        << "[general]\n"
        << "enabled = " << BoolStr(enabled) << "\n"
        << "preset = " << PresetToString(preset) << "\n"
        << "block_f12_toolbar = " << BoolStr(blockF12Toolbar) << "\n"
        << "right_click_cancels_tool = " << BoolStr(rightClickCancelsTool) << "\n"
        << "right_click_drag_threshold_px = " << rightClickDragThresholdPx << "\n"
        << "ticker_feedback = " << BoolStr(tickerFeedback) << "\n"
        << "cycle_reset_ms = " << cycleResetMs << "\n"
        << "log_level = " << LogLevelToString(logLevel) << "\n\n"
        << "[bindings]\n"
        << "# Custom overrides (format: KeyCombo = action_name; use `none` to unbind or `block` to swallow)\n";

    for (const auto& [combo, action] : customBindings)
    {
        out << combo.ToString() << " = " << ActionToName(action) << "\n";
    }

    return out.good();
}

} // namespace sc3k::hotkeys

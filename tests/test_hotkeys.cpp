#include "ActionDefs.h"
#include "HotkeyRouter.h"
#include "KeyBinding.h"
#include "PluginSettings.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace sc3k::hotkeys;

namespace
{

int gPassed = 0;

void Expect(bool cond, const char* expr, int line)
{
    if (!cond)
    {
        std::cerr << "FAIL at line " << line << ": " << expr << "\n";
        std::exit(1);
    }
    ++gPassed;
}

#define EXPECT(expr) Expect((expr), #expr, __LINE__)

void TestActionDefs()
{
    ActionId id = ActionId::None;
    EXPECT(ParseActionName("pause_toggle", id) && id == ActionId::PauseToggle);
    EXPECT(ParseActionName("PAUSE", id) && id == ActionId::PauseToggle);
    EXPECT(ParseActionName("bulldoze", id) && id == ActionId::Demolish);
    EXPECT(ParseActionName("quick-save", id) && id == ActionId::SaveCity);
    EXPECT(ParseActionName("cycle_residential", id) && id == ActionId::CycleResidential);
    EXPECT(ParseActionName("view_cycle_underground", id) && id == ActionId::ViewCycleUnderground);
    EXPECT(ParseActionName("unbind", id) && id == ActionId::None);
    EXPECT(ParseActionName("block", id) && id == ActionId::Block);
    EXPECT(!ParseActionName("not_a_real_action", id));

    const auto* demolishInfo = FindActionById(ActionId::Demolish);
    EXPECT(demolishInfo != nullptr);
    EXPECT(demolishInfo->nativeHotkeyId == NativeHotkeyId::kDemolish);

    const auto resSeq = GetCycleSequence(ActionId::CycleResidential);
    EXPECT(resSeq.size() == 3);
    EXPECT(resSeq[0] == ActionId::ZoneResLow);
    EXPECT(resSeq[1] == ActionId::ZoneResMed);
    EXPECT(resSeq[2] == ActionId::ZoneResHigh);

    EXPECT(GetCycleSequence(ActionId::Road).empty());
}

void TestKeyComboParsingAndFormatting()
{
    KeyCombo c;
    EXPECT(KeyCombo::Parse("Space", c) && c.vk == KeyCode::kSpace && c.mods == kModNone);
    EXPECT(c.ToString() == "Space");

    EXPECT(KeyCombo::Parse("Shift+Z", c) && c.vk == 'Z' && c.mods == kModShift);
    EXPECT(c.ToString() == "Shift+Z");

    EXPECT(KeyCombo::Parse("Ctrl+Alt+Shift+F11", c) &&
           c.vk == KeyCode::kF1 + 10 &&
           c.mods == (kModCtrl | kModAlt | kModShift));
    EXPECT(c.ToString() == "Ctrl+Shift+Alt+F11");

    EXPECT(KeyCombo::Parse("backtick", c) && c.vk == KeyCode::kBacktick && c.mods == kModNone);
    EXPECT(KeyCombo::Parse("`", c) && c.vk == KeyCode::kBacktick);
    EXPECT(KeyCombo::Parse("Shift+~", c) && c.vk == KeyCode::kBacktick && c.mods == kModShift);

    EXPECT(KeyCombo::Parse("Mouse4", c) && c.vk == KeyCode::kMouse4 && c.IsMouseButton());
    EXPECT(KeyCombo::Parse("XButton2", c) && c.vk == KeyCode::kMouse5 && c.IsMouseButton());
    EXPECT(c.ToString() == "Mouse5");

    EXPECT(KeyCombo::Parse("Numpad7", c) && c.vk == KeyCode::kNumpad0 + 7);
    EXPECT(c.ToString() == "Numpad7");

    EXPECT(!KeyCombo::Parse("", c));
    EXPECT(!KeyCombo::Parse("Super+A", c));
    EXPECT(!KeyCombo::Parse("F13", c));
}

void TestPresetsAndZeroPluginConflicts()
{
    PluginSettings modern;
    modern.preset = HotkeyPreset::Modern;
    const auto modernMap = modern.BuildEffectiveBindings();

    // Must never collide with SC3K-ModernCamera (W, A, S, D, Q, E)
    for (char ch : { 'W', 'A', 'S', 'D', 'Q', 'E' })
    {
        EXPECT(modernMap.find(KeyCombo{ static_cast<uint32_t>(ch), kModNone }) == modernMap.end());
    }

    // Must never collide with SC3K-CustomMusic (Alt+P, Alt+], Alt+[, Alt+=, Alt+-, Alt+M)
    for (uint32_t vk : {
             static_cast<uint32_t>('P'),
             KeyCode::kRightBracket,
             KeyCode::kLeftBracket,
             KeyCode::kEquals,
             KeyCode::kMinus,
             static_cast<uint32_t>('M') })
    {
        EXPECT(modernMap.find(KeyCombo{ vk, kModAlt }) == modernMap.end());
    }

    // Verify core modern bindings
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kSpace, kModNone }) == ActionId::PauseToggle);
    EXPECT(modernMap.at(KeyCombo{ '1', kModNone }) == ActionId::SpeedTurtle);
    EXPECT(modernMap.at(KeyCombo{ '4', kModNone }) == ActionId::SpeedSwallow);
    EXPECT(modernMap.at(KeyCombo{ '5', kModNone }) == ActionId::SpeedPause);
    EXPECT(modernMap.at(KeyCombo{ 'Z', kModNone }) == ActionId::CycleResidential);
    EXPECT(modernMap.at(KeyCombo{ 'X', kModNone }) == ActionId::CycleCommercial);
    EXPECT(modernMap.at(KeyCombo{ 'C', kModNone }) == ActionId::CycleIndustrial);
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kTab, kModNone }) == ActionId::ViewCycleUnderground);
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kF5, kModNone }) == ActionId::SaveCity);
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kF11, kModNone }) == ActionId::ToggleUi);
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kF12, kModNone }) == ActionId::Block);
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kMouse4, kModNone }) == ActionId::CancelTool);
    EXPECT(modernMap.at(KeyCombo{ KeyCode::kMouse5, kModNone }) == ActionId::Demolish);

    // wasd_minimal keeps Space & 1-5 stock, only restores Z/X/C + F5 + F12 guard
    PluginSettings minimal;
    minimal.preset = HotkeyPreset::WasdMinimal;
    const auto minMap = minimal.BuildEffectiveBindings();
    EXPECT(minMap.find(KeyCombo{ KeyCode::kSpace, kModNone }) == minMap.end());
    EXPECT(minMap.find(KeyCombo{ '1', kModNone }) == minMap.end());
    EXPECT(minMap.at(KeyCombo{ 'Z', kModNone }) == ActionId::CycleResidential);
    EXPECT(minMap.at(KeyCombo{ KeyCode::kF5, kModNone }) == ActionId::SaveCity);
    EXPECT(minMap.at(KeyCombo{ KeyCode::kF12, kModNone }) == ActionId::Block);

    // classic + blockF12Toolbar=false yields zero overrides
    PluginSettings classic;
    classic.preset = HotkeyPreset::Classic;
    classic.blockF12Toolbar = false;
    EXPECT(classic.BuildEffectiveBindings().empty());
}

void TestIniRoundTripAndOverrides()
{
    const auto tempIni = std::filesystem::temp_directory_path() / "sc3k_modern_hotkeys_test.ini";

    // Write INI with UTF-8 BOM, inline comments, preset unbind (`none`), and custom binding
    {
        std::ofstream out(tempIni, std::ios::binary | std::ios::trunc);
        out << "\xEF\xBB\xBF"
            << "[general]\n"
            << "enabled = true # keep active\n"
            << "preset = modern ; base preset\n"
            << "block_f12_toolbar = true\n"
            << "right_click_cancels_tool = true\n"
            << "right_click_drag_threshold_px = 7\n"
            << "ticker_feedback = false\n"
            << "cycle_reset_ms = 2500\n"
            << "log_level = verbose\n"
            << "\n"
            << "[bindings]\n"
            << "5 = none # restore stock zoom 5\n"
            << "F6 = load_city ; custom quick load\n"
            << "Shift+G = toggle_grid\n";
    }

    PluginSettings loaded;
    EXPECT(loaded.Load(tempIni));
    EXPECT(loaded.enabled);
    EXPECT(loaded.preset == HotkeyPreset::Modern);
    EXPECT(loaded.rightClickCancelsTool);
    EXPECT(loaded.rightClickDragThresholdPx == 7);
    EXPECT(!loaded.tickerFeedback);
    EXPECT(loaded.cycleResetMs == 2500);
    EXPECT(loaded.logLevel == LogLevel::Verbose);

    const auto eff = loaded.BuildEffectiveBindings();
    EXPECT(eff.find(KeyCombo{ '5', kModNone }) == eff.end()); // removed via `none`
    EXPECT(eff.at(KeyCombo{ KeyCode::kF1 + 5, kModNone }) == ActionId::LoadCity);
    EXPECT(eff.at(KeyCombo{ 'G', kModShift }) == ActionId::ToggleGrid);

    // Save and reload cleanly
    const auto savedIni = std::filesystem::temp_directory_path() / "sc3k_modern_hotkeys_saved.ini";
    EXPECT(loaded.Save(savedIni));
    PluginSettings reloaded;
    EXPECT(reloaded.Load(savedIni));
    EXPECT(reloaded.rightClickCancelsTool == loaded.rightClickCancelsTool);
    EXPECT(reloaded.cycleResetMs == 2500);
    EXPECT(reloaded.BuildEffectiveBindings() == eff);

    std::error_code ec;
    std::filesystem::remove(tempIni, ec);
    std::filesystem::remove(savedIni, ec);
}

void TestRouterCyclingAndSuppression()
{
    PluginSettings cfg;
    cfg.preset = HotkeyPreset::Modern;
    cfg.cycleResetMs = 1500;
    cfg.rightClickCancelsTool = true;
    cfg.rightClickDragThresholdPx = 5;

    std::vector<std::pair<ActionId, std::string>> fired;
    HotkeyRouter router;
    router.SetDispatcher([&](ActionId id, const std::string& hint) {
        fired.emplace_back(id, hint);
        return true;
    });
    router.Configure(cfg);

    // Tap Z 4 times -> Low -> Med -> High -> Low
    EXPECT(router.HandleKeyDown('Z', kModNone, false, 1000));
    EXPECT(router.HandleChar(1002)); // paired WM_CHAR suppressed
    EXPECT(router.HandleKeyUp('Z')); // paired WM_KEYUP suppressed
    EXPECT(!router.HandleKeyUp('Z')); // second keyup not suppressed

    // Key repeat while holding Z is swallowed without advancing cycle
    EXPECT(router.HandleKeyDown('Z', kModNone, true, 1050));
    EXPECT(fired.size() == 1);

    EXPECT(router.HandleKeyDown('Z', kModNone, false, 1200));
    EXPECT(router.HandleKeyDown('Z', kModNone, false, 1400));
    EXPECT(router.HandleKeyDown('Z', kModNone, false, 1600));
    EXPECT(fired.size() == 4);
    EXPECT(fired[0].first == ActionId::ZoneResLow);
    EXPECT(fired[1].first == ActionId::ZoneResMed);
    EXPECT(fired[2].first == ActionId::ZoneResHigh);
    EXPECT(fired[3].first == ActionId::ZoneResLow);
    EXPECT(!fired[0].second.empty()); // ticker feedback hint populated

    // Timeout (> 1500 ms) resets cycle back to Low instead of Med
    EXPECT(router.HandleKeyDown('Z', kModNone, false, 5000));
    EXPECT(fired.back().first == ActionId::ZoneResLow);

    // Picking a different key resets Z cycle too
    EXPECT(router.HandleKeyDown('X', kModNone, false, 5100));
    EXPECT(fired.back().first == ActionId::ZoneComLow);
    EXPECT(router.HandleKeyDown('Z', kModNone, false, 5200));
    EXPECT(fired.back().first == ActionId::ZoneResLow);

    // Ctrl+Alt+Shift+C must NEVER be intercepted (even if C is bound!)
    EXPECT(!router.HandleKeyDown('C', kModCtrl | kModAlt | kModShift, false, 5300));

    // F12 is blocked (consumed, no action dispatched)
    const size_t beforeF12 = fired.size();
    EXPECT(router.HandleKeyDown(KeyCode::kF12, kModNone, false, 5400));
    EXPECT(fired.size() == beforeF12);

    // Mouse4 / Mouse5 dispatch CancelTool / Demolish (and fall back cleanly when Shift held)
    EXPECT(router.HandleMouseXButtonDown(KeyCode::kMouse4, kModNone, 5500));
    EXPECT(fired.back().first == ActionId::CancelTool);
    EXPECT(router.HandleMouseXButtonDown(KeyCode::kMouse5, kModShift, 5600));
    EXPECT(fired.back().first == ActionId::Demolish);

    // Quick stationary right-click cancels tool
    router.HandleRightButtonDown(200, 200, 6000);
    EXPECT(router.HandleRightButtonUp(203, 198, 6120));
    EXPECT(fired.back().first == ActionId::CancelTool);

    // Right-drag scrolling (> threshold px) does NOT trigger CancelTool
    const size_t beforeDrag = fired.size();
    router.HandleRightButtonDown(200, 200, 7000);
    EXPECT(!router.HandleRightButtonUp(230, 200, 7100));
    EXPECT(fired.size() == beforeDrag);

    // Long right-hold (> 350 ms) does NOT trigger CancelTool
    router.HandleRightButtonDown(200, 200, 8000);
    EXPECT(!router.HandleRightButtonUp(200, 200, 8500));
    EXPECT(fired.size() == beforeDrag);

    // Disabled plugin passes everything through
    cfg.enabled = false;
    router.Configure(cfg);
    EXPECT(!router.HandleKeyDown(KeyCode::kSpace, kModNone, false, 9000));
    EXPECT(!router.HandleMouseXButtonDown(KeyCode::kMouse4, kModNone, 9050));
}

} // namespace

int main()
{
    TestActionDefs();
    TestKeyComboParsingAndFormatting();
    TestPresetsAndZeroPluginConflicts();
    TestIniRoundTripAndOverrides();
    TestRouterCyclingAndSuppression();

    std::cout << "All " << gPassed << " SC3K-ModernHotkeys unit assertions passed!\n";
    return 0;
}

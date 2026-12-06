#include "ActionDefs.h"
#include "HotkeyRouter.h"
#include "KeyBinding.h"
#include "Logger.h"
#include "PluginPaths.h"
#include "PluginSettings.h"
#include "SC3KActionExecutor.h"

#include "cGZMessage.h"
#include "cGZWndProcHookData.h"
#include "cIGZApp.h"
#include "cIGZCheatCodeManager.h"
#include "cIGZCOM.h"
#include "cIGZFrameWork.h"
#include "cIGZMessageServer.h"
#include "cIGZMessageTarget.h"
#include "cIGZString.h"
#include "cIGZWin.h"
#include "cIGZWinMgr.h"
#include "cISC3App.h"
#include "cISC3WinCityView.h"
#include "cRZAutoRefCount.h"
#include "cRZBaseString.h"
#include "cRZCOMDllDirector.h"
#include "GZServPtrs.h"

#include <windows.h>
#include <windowsx.h>

#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace sc3k::hotkeys
{

namespace
{

// Unique 32-bit GZCOM Director ID for SC3K-ModernHotkeys.
constexpr uint32_t kModernHotkeysDirectorID = 0xE47C29B1;
constexpr uint32_t kMessageCheatIssued = 0x230E27AC;
constexpr std::string_view kPluginVersion = "1.0.0";

// Unique Cheat IDs
constexpr uint32_t kCheatHotkeysToggle = 0x8C420201;
constexpr uint32_t kCheatHotkeysPreset = 0x8C420202;
constexpr uint32_t kCheatHotkeysBlockF12 = 0x8C420203;
constexpr uint32_t kCheatHotkeysRightClick = 0x8C420204;
constexpr uint32_t kCheatHotkeysList = 0x8C420205;
constexpr uint32_t kCheatHotkeysReload = 0x8C420206;
constexpr uint32_t kCheatHotkeysHelp = 0x8C420207;

const std::array<std::pair<uint32_t, std::string_view>, 7> kCheatRegistrations = {
    std::pair(kCheatHotkeysToggle, std::string_view("ModernHotkeys")),
    std::pair(kCheatHotkeysPreset, std::string_view("HotkeysPreset")),
    std::pair(kCheatHotkeysBlockF12, std::string_view("HotkeysBlockF12")),
    std::pair(kCheatHotkeysRightClick, std::string_view("HotkeysRightClick")),
    std::pair(kCheatHotkeysList, std::string_view("HotkeysList")),
    std::pair(kCheatHotkeysReload, std::string_view("HotkeysReload")),
    std::pair(kCheatHotkeysHelp, std::string_view("HotkeysHelp")),
};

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

bool EqualsIgnoreCase(std::string_view a, std::string_view b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i)
    {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
        {
            return false;
        }
    }
    return true;
}

uint32_t ResolveCheatID(const cGZMessage& msg)
{
    const auto* cheatStr = reinterpret_cast<const cIGZString*>(static_cast<uintptr_t>(msg.dwData2));
    if (cheatStr && cheatStr->ToChar())
    {
        const std::string_view entered(cheatStr->ToChar(), cheatStr->Strlen());
        const size_t sep = entered.find_first_of(" \t\r\n");
        const std::string_view cmd = entered.substr(0, sep);
        for (const auto& [id, name] : kCheatRegistrations)
        {
            if (EqualsIgnoreCase(cmd, name))
            {
                return id;
            }
        }
    }
    return msg.dwData1;
}

std::string GetCheatArguments(const cGZMessage& msg)
{
    const auto* cheatStr = reinterpret_cast<const cIGZString*>(static_cast<uintptr_t>(msg.dwData2));
    if (!cheatStr || !cheatStr->ToChar())
    {
        return {};
    }
    const std::string_view entered(cheatStr->ToChar(), cheatStr->Strlen());
    const size_t sep = entered.find_first_of(" \t\r\n");
    return (sep == std::string_view::npos) ? std::string() : Trim(entered.substr(sep + 1));
}

uint8_t QueryCurrentModifiers()
{
    uint8_t mods = kModNone;
    if ((GetKeyState(VK_CONTROL) & 0x8000) != 0) mods |= kModCtrl;
    if ((GetKeyState(VK_SHIFT) & 0x8000) != 0) mods |= kModShift;
    if ((GetKeyState(VK_MENU) & 0x8000) != 0) mods |= kModAlt;
    return mods;
}

bool IsWindowsSuperKeyDown()
{
    return ((GetKeyState(VK_LWIN) & 0x8000) != 0) || ((GetKeyState(VK_RWIN) & 0x8000) != 0);
}

bool IsForegroundCurrentProcess()
{
    DWORD foregroundPid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &foregroundPid);
    return foregroundPid == GetCurrentProcessId();
}

bool IsCityViewFocused(cIGZWin* cityWin, cIGZWin* focusWin)
{
    if (!cityWin || !focusWin)
    {
        return false;
    }
    return focusWin == cityWin
        || cityWin->IsWinInChildChain(focusWin)
        || focusWin->IsWinInParentChain(cityWin);
}

bool IsCursorOverCityView(cIGZWinMgr* winMgr, cIGZWin* cityWin)
{
    if (!winMgr || !cityWin)
    {
        return false;
    }
    int32_t cursorX = 0;
    int32_t cursorY = 0;
    winMgr->GetCursorScreenPosition(cursorX, cursorY);
    cIGZWin* const hitWin = winMgr->GetWindowFromPoint(cursorX, cursorY);
    const bool withinCity = cityWin->IsPointInWindowScreenCoordinates(cursorX, cursorY);
    return withinCity || !hitWin || IsCityViewFocused(cityWin, hitWin);
}

class ModernHotkeysDirector final : public cRZCOMDllDirector, public cIGZMessageTarget
{
public:
    uint32_t GetDirectorID() const override
    {
        return kModernHotkeysDirectorID;
    }

    bool QueryInterface(uint32_t riid, void** ppvObj) override
    {
        if (!ppvObj)
        {
            return false;
        }
        if (riid == GZIID_cIGZMessageTarget)
        {
            *ppvObj = static_cast<cIGZMessageTarget*>(this);
            AddRef();
            return true;
        }
        return cRZCOMDllDirector::QueryInterface(riid, ppvObj);
    }

    uint32_t AddRef() override { return cRZCOMDllDirector::AddRef(); }
    uint32_t Release() override { return cRZCOMDllDirector::Release(); }

    bool OnStart(cIGZCOM* com) override
    {
        PluginPaths::Initialize();
        Logger::Get().Initialize(PluginPaths::LogFile());
        Logger::Get().Info(std::string("SC3K-ModernHotkeys v") + std::string(kPluginVersion) + " starting.");

        cIGZFrameWork* const framework = com ? com->FrameWork() : nullptr;
        if (!framework || !framework->AddHook(this))
        {
            Logger::Get().Error("Failed to register GZCOM framework hook.");
            return false;
        }
        hookRegistered_ = true;
        return true;
    }

    bool PostAppInit() override
    {
        cIGZApp* const rawApp = mpFrameWork ? mpFrameWork->Application() : nullptr;
        if (!rawApp || !rawApp->QueryInterface(GZIID_cISC3App, app_.AsPPVoid()))
        {
            Logger::Get().Error("Could not acquire cISC3App interface.");
            return true;
        }

        std::error_code ec;
        if (!std::filesystem::exists(PluginPaths::SettingsFile(), ec))
        {
            settings_.Save(PluginPaths::SettingsFile());
            Logger::Get().Info("Created default settings file at: " + PluginPaths::SettingsFile().string());
        }
        else
        {
            settings_.Load(PluginPaths::SettingsFile());
        }

        Logger::Get().SetLevel(settings_.logLevel);

        router_.SetDispatcher([this](ActionId action, const std::string& hint) {
            return SC3KActionExecutor::Execute(app_, action, hint);
        });
        router_.Configure(settings_);

        RegisterCheats();
        RegisterWndProcHook();

        Logger::Get().Info(
            "SC3K-ModernHotkeys initialized (preset=" + PluginSettings::PresetToString(settings_.preset)
            + ", bindings=" + std::to_string(router_.ActiveBindings().size()) + ").");
        return true;
    }

    bool PreAppShutdown() override { ShutdownPlugin(); return true; }
    bool PostAppShutdown() override { ShutdownPlugin(); return true; }
    bool AbortiveQuit() override { ShutdownPlugin(); return true; }

    bool DoMessage(cGZMessage& message) override
    {
        if (message.dwMessageType == kGZMessageWndProcHook)
        {
            HandleWndProc(message);
            return true;
        }

        if (message.dwMessageType == kMessageCheatIssued)
        {
            HandleCheat(message);
            return true;
        }

        return true;
    }

private:
    void RegisterCheats()
    {
        cIGZCheatCodeManager* const ccm = app_ ? app_->GetCheatCodeManager() : nullptr;
        if (!ccm)
        {
            Logger::Get().Warning("CheatCodeManager unavailable; in-game Hotkeys commands not registered.");
            return;
        }
        for (const auto& [id, name] : kCheatRegistrations)
        {
            const cRZBaseString gzName(name.data(), name.size());
            ccm->RegisterCheatCode(id, gzName);
            ccm->AddNotification(this, id);
        }
        cheatsRegistered_ = true;
    }

    void UnregisterCheats()
    {
        if (!cheatsRegistered_ || !app_)
        {
            return;
        }
        if (cIGZCheatCodeManager* const ccm = app_->GetCheatCodeManager())
        {
            for (const auto& [id, _] : kCheatRegistrations)
            {
                ccm->RemoveNotification(this, id);
                ccm->UnregisterCheatCode(id);
            }
        }
        cheatsRegistered_ = false;
    }

    void RegisterWndProcHook()
    {
        cIGZMessageServerPtr msgServer;
        if (msgServer && msgServer->AddNotification(this, kGZMessageWndProcHook))
        {
            wndProcRegistered_ = true;
            Logger::Get().Info("Installed WndProc hotkey router.");
        }
    }

    void UnregisterWndProcHook()
    {
        if (!wndProcRegistered_)
        {
            return;
        }
        cIGZMessageServerPtr msgServer;
        if (msgServer)
        {
            msgServer->RemoveNotification(this, kGZMessageWndProcHook);
        }
        wndProcRegistered_ = false;
    }

    bool HasActiveCityFocus(cIGZWinMgr* winMgr, cIGZWin*& outCityWin) const
    {
        outCityWin = nullptr;

        if (!app_ || !app_->GetCity() || !winMgr || winMgr->IsModal() || !IsForegroundCurrentProcess())
        {
            return false;
        }

        cISC3WinCityView* const winCityView = app_->GetISC3WinCityView();
        if (!winCityView || !winCityView->GetCurrentView())
        {
            return false;
        }

        cIGZWin* const cityWin = winCityView->AsIGZWin();
        cIGZWin* const focusWin = winMgr->GZGetFocus();
        if (!IsCityViewFocused(cityWin, focusWin))
        {
            return false;
        }

        outCityWin = cityWin;
        return true;
    }

    void HandleWndProc(cGZMessage& message)
    {
        auto* hook = reinterpret_cast<cGZWndProcHookData*>(static_cast<uintptr_t>(message.dwData1));
        if (!hook || hook->handled)
        {
            return;
        }

        if (hook->msg == WM_KILLFOCUS || (hook->msg == WM_ACTIVATEAPP && hook->wParam == FALSE))
        {
            router_.ResetState();
            return;
        }

        if (!settings_.enabled)
        {
            return;
        }

        const uint64_t nowMs = GetTickCount64();

        // Always allow paired keyup / char suppression to finish cleanly even if focus just changed
        // (for instance, right after pressing F5 to open Save City or a dialog hotkey).
        if (hook->msg == WM_KEYUP || hook->msg == WM_SYSKEYUP)
        {
            if (router_.HandleKeyUp(static_cast<uint32_t>(hook->wParam)))
            {
                hook->handled = TRUE;
            }
            return;
        }

        if (hook->msg == WM_CHAR)
        {
            if (router_.HandleChar(nowMs))
            {
                hook->handled = TRUE;
            }
            return;
        }

        // Special-case F12 Steam screenshot guard: block stock F12 toolbar toggle anywhere in-city
        // (even if focus is on the toolbar/sidebar) whenever a non-modal city is loaded.
        if ((hook->msg == WM_KEYDOWN || hook->msg == WM_SYSKEYDOWN) &&
            settings_.blockF12Toolbar &&
            hook->wParam == VK_F12 &&
            QueryCurrentModifiers() == kModNone &&
            !IsWindowsSuperKeyDown() &&
            app_ && app_->GetCity() && IsForegroundCurrentProcess())
        {
            cIGZWinMgrPtr winMgr;
            if (winMgr && !winMgr->IsModal())
            {
                const auto it = router_.ActiveBindings().find(KeyCombo{ KeyCode::kF12, kModNone });
                if (it != router_.ActiveBindings().end() && it->second == ActionId::Block)
                {
                    router_.HandleKeyDown(KeyCode::kF12, kModNone, (hook->lParam & (1 << 30)) != 0, nowMs);
                    hook->handled = TRUE;
                    return;
                }
            }
        }

        // All other keyboard and mouse hotkeys require active non-modal city canvas focus
        // (so typing in save/load/rename/cheat text boxes is never interrupted).
        cIGZWin* cityWin = nullptr;

        if (hook->msg == WM_KEYDOWN || hook->msg == WM_SYSKEYDOWN)
        {
            cIGZWinMgrPtr winMgr;
            if (IsWindowsSuperKeyDown() || !HasActiveCityFocus(winMgr, cityWin))
            {
                return;
            }

            const uint32_t vk = static_cast<uint32_t>(hook->wParam);
            const uint8_t mods = QueryCurrentModifiers();
            const bool isRepeat = (hook->lParam & (1 << 30)) != 0;

            if (router_.HandleKeyDown(vk, mods, isRepeat, nowMs))
            {
                hook->handled = TRUE;
            }
            return;
        }

        if (hook->msg == WM_XBUTTONDOWN)
        {
            cIGZWinMgrPtr winMgr;
            if (!HasActiveCityFocus(winMgr, cityWin))
            {
                return;
            }

            const WORD btn = GET_XBUTTON_WPARAM(hook->wParam);
            const uint32_t mouseVk = (btn == XBUTTON1)
                ? KeyCode::kMouse4
                : (btn == XBUTTON2 ? KeyCode::kMouse5 : 0);
            if (mouseVk != 0 && router_.HandleMouseXButtonDown(mouseVk, QueryCurrentModifiers(), nowMs))
            {
                hook->handled = TRUE;
            }
            return;
        }

        if (hook->msg == WM_XBUTTONUP)
        {
            // Swallow paired XBUTTONUP for bound thumb buttons so DefWindowProc won't emit WM_APPCOMMAND.
            const WORD btn = GET_XBUTTON_WPARAM(hook->wParam);
            const uint32_t mouseVk = (btn == XBUTTON1)
                ? KeyCode::kMouse4
                : (btn == XBUTTON2 ? KeyCode::kMouse5 : 0);
            if (mouseVk != 0)
            {
                const auto& bindings = router_.ActiveBindings();
                if (bindings.find(KeyCombo{ mouseVk, QueryCurrentModifiers() }) != bindings.end() ||
                    bindings.find(KeyCombo{ mouseVk, kModNone }) != bindings.end())
                {
                    hook->handled = TRUE;
                }
            }
            return;
        }

        if (hook->msg == WM_RBUTTONDOWN)
        {
            // Never set hook->handled on WM_RBUTTONDOWN so SC3K's right-drag map scrolling works untouched.
            cIGZWinMgrPtr winMgr;
            if (settings_.rightClickCancelsTool &&
                HasActiveCityFocus(winMgr, cityWin) &&
                IsCursorOverCityView(winMgr, cityWin))
            {
                router_.HandleRightButtonDown(
                    static_cast<int32_t>(GET_X_LPARAM(hook->lParam)),
                    static_cast<int32_t>(GET_Y_LPARAM(hook->lParam)),
                    nowMs);
            }
            return;
        }

        if (hook->msg == WM_RBUTTONUP)
        {
            // Pass WM_RBUTTONUP through to SC3K too so right-drag state cleans up cleanly,
            // then invoke CancelTool only if it was a brief stationary click.
            cIGZWinMgrPtr winMgr;
            if (settings_.rightClickCancelsTool && HasActiveCityFocus(winMgr, cityWin))
            {
                router_.HandleRightButtonUp(
                    static_cast<int32_t>(GET_X_LPARAM(hook->lParam)),
                    static_cast<int32_t>(GET_Y_LPARAM(hook->lParam)),
                    nowMs);
            }
            return;
        }
    }

    void ApplyAndSaveSettings()
    {
        Logger::Get().SetLevel(settings_.logLevel);
        router_.Configure(settings_);
        settings_.Save(PluginPaths::SettingsFile());
    }

    void HandleCheat(const cGZMessage& message)
    {
        const uint32_t id = ResolveCheatID(message);
        const std::string args = GetCheatArguments(message);

        switch (id)
        {
        case kCheatHotkeysToggle:
            settings_.enabled = !settings_.enabled;
            ApplyAndSaveSettings();
            SC3KActionExecutor::ShowDialog(
                "SC3K Modern Hotkeys",
                std::string("SC3K-ModernHotkeys is now ") + (settings_.enabled ? "ENABLED." : "DISABLED."));
            break;

        case kCheatHotkeysPreset:
        {
            if (args.empty())
            {
                SC3KActionExecutor::ShowDialog(
                    "SC3K Modern Hotkeys",
                    "Current preset: " + PluginSettings::PresetToString(settings_.preset)
                        + "\n\nUsage: HotkeysPreset <modern|wasd_minimal|classic>");
                break;
            }
            HotkeyPreset newPreset = settings_.preset;
            if (!PluginSettings::ParsePreset(args, newPreset))
            {
                SC3KActionExecutor::ShowDialog(
                    "SC3K Modern Hotkeys",
                    "Unknown preset: " + args + "\n\nValid presets: modern, wasd_minimal, classic",
                    true);
                break;
            }
            settings_.preset = newPreset;
            ApplyAndSaveSettings();
            SC3KActionExecutor::ShowDialog(
                "SC3K Modern Hotkeys",
                "Switched hotkey preset to: " + PluginSettings::PresetToString(settings_.preset)
                    + "\nActive custom bindings: " + std::to_string(router_.ActiveBindings().size()));
            break;
        }

        case kCheatHotkeysBlockF12:
            settings_.blockF12Toolbar = !settings_.blockF12Toolbar;
            ApplyAndSaveSettings();
            SC3KActionExecutor::ShowDialog(
                "SC3K Modern Hotkeys",
                std::string("Block F12 toolbar toggle (Steam screenshots): ")
                    + (settings_.blockF12Toolbar ? "ENABLED." : "DISABLED."));
            break;

        case kCheatHotkeysRightClick:
            settings_.rightClickCancelsTool = !settings_.rightClickCancelsTool;
            ApplyAndSaveSettings();
            SC3KActionExecutor::ShowDialog(
                "SC3K Modern Hotkeys",
                std::string("Quick right-click cancels active tool: ")
                    + (settings_.rightClickCancelsTool ? "ENABLED." : "DISABLED.")
                    + "\n(Right-click dragging still scrolls the map normally.)");
            break;

        case kCheatHotkeysList:
            SC3KActionExecutor::ShowDialog(
                "SC3K Modern Hotkeys - Active Bindings",
                router_.FormatActiveBindingsSummary());
            break;

        case kCheatHotkeysReload:
        {
            const bool loaded = settings_.Load(PluginPaths::SettingsFile());
            Logger::Get().SetLevel(settings_.logLevel);
            router_.Configure(settings_);
            SC3KActionExecutor::ShowDialog(
                "SC3K Modern Hotkeys",
                loaded
                    ? ("Reloaded settings from:\n" + PluginPaths::SettingsFile().string()
                       + "\nPreset: " + PluginSettings::PresetToString(settings_.preset)
                       + " (" + std::to_string(router_.ActiveBindings().size()) + " bindings)")
                    : ("Could not read settings file:\n" + PluginPaths::SettingsFile().string()),
                !loaded);
            break;
        }

        case kCheatHotkeysHelp:
        {
            std::ostringstream ss;
            ss << "SC3K-ModernHotkeys v" << kPluginVersion << "\n"
               << "Preset: " << PluginSettings::PresetToString(settings_.preset)
               << "  |  Enabled: " << (settings_.enabled ? "Yes" : "No") << "\n\n"
               << "Modern Preset Highlights (compatible with SC3K-ModernCamera & SC3K-CustomMusic):\n"
               << "  Space / 1-4 / 5    : Pause/Resume, Turtle/Llama/Cheetah/Swallow, Pause\n"
               << "  Z / X / C          : Smart-cycle Light -> Med -> Dense R / C / I Zoning\n"
               << "  Shift+Z/X/C        : Direct Dense R / C / I Zoning\n"
               << "  Tab / Shift+Tab    : Cycle Surface -> Pipes -> Subway / Return Surface\n"
               << "  ` / Shift+`        : Toggle Pipes / Subway View\n"
               << "  Home               : Center on City Home\n"
               << "  F5 / F11 / F12     : Save City / Toggle UI / Blocked for Steam\n"
               << "  Mouse4 / Mouse5    : Cancel Tool / Bulldoze\n\n"
               << "Cheat Commands (Ctrl+Alt+Shift+C):\n"
               << "  ModernHotkeys, HotkeysPreset <modern|wasd_minimal|classic>\n"
               << "  HotkeysBlockF12, HotkeysRightClick, HotkeysList, HotkeysReload\n\n"
               << "Config file:\n" << PluginPaths::SettingsFile().string();
            SC3KActionExecutor::ShowDialog("SC3K Modern Hotkeys - Help", ss.str());
            break;
        }
        }
    }

    void ShutdownPlugin()
    {
        if (shutdownComplete_)
        {
            return;
        }
        shutdownComplete_ = true;

        UnregisterWndProcHook();
        UnregisterCheats();
        router_.ResetState();
        app_.Reset();

        if (hookRegistered_ && mpFrameWork)
        {
            mpFrameWork->RemoveHook(this);
            hookRegistered_ = false;
        }

        Logger::Get().Info("SC3K-ModernHotkeys shut down cleanly.");
        Logger::Get().Shutdown();
    }

    cRZAutoRefCount<cISC3App> app_;
    PluginSettings settings_;
    HotkeyRouter router_;
    bool hookRegistered_ = false;
    bool cheatsRegistered_ = false;
    bool wndProcRegistered_ = false;
    bool shutdownComplete_ = false;
};

} // namespace

} // namespace sc3k::hotkeys

cRZCOMDllDirector* RZGetCOMDllDirector()
{
    static sc3k::hotkeys::ModernHotkeysDirector director;
    return &director;
}

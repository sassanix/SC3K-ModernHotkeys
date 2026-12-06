#include "SC3KActionExecutor.h"

#include "Logger.h"

#include "cGZMessage.h"
#include "cIGZMessageServer.h"
#include "cIGZWin.h"
#include "cIGZWinMgr.h"
#include "cISC3App.h"
#include "cISC3City.h"
#include "cISC3CityView.h"
#include "cISC3WinCityView.h"
#include "cRZBaseString.h"
#include "GZServPtrs.h"

#include <windows.h>

#include <cstdint>

namespace sc3k::hotkeys
{

namespace
{

// Verified retail SC3KU message IDs and view IDs.
constexpr uint32_t kWnMsgSetCityViewParams = 0x635ee3c3;
constexpr uint32_t kApMsgCreateNotificationWithTickerInfo = 0xa460ed02;
constexpr uint32_t kCityViewDefaultFlagsRequest = 0xFFFFFFFFu;

constexpr int32_t kCityViewSurface = 0;
constexpr int32_t kCityViewSubway = 1;
constexpr int32_t kCityViewWaterPipes = 2;

struct SC3NewsMessage
{
    uint32_t result = 0;
    uint32_t group = 0;
    uint32_t instance = 0;
    cIGZString* text = nullptr;
    cGZMessage message = cGZMessage(0, 0, 0, 0);
};

struct SC3TickerInfo
{
    uint8_t priority = 2;
    uint8_t flags = 0;
    uint16_t padding = 0;
    uint32_t fontColor = 0xFFFF;
    uint32_t backgroundColor = 0;
    uint32_t maxRepeat = 1;
};

static_assert(sizeof(SC3TickerInfo) == 16, "SC3TickerInfo must be 16 bytes");
static_assert(sizeof(cGZMessage) == 16, "cGZMessage must be 16 bytes");

bool SetDirectGameSpeed(cISC3City* city, int32_t speedLevel)
{
    if (!city || speedLevel < 1 || speedLevel > 4)
    {
        return false;
    }

    if (city->IsPaused() && !city->IsDisasterActive() && city->CanPlayerPauseUnpause())
    {
        city->Unpause();
    }

    if (!city->CanPlayerChangeSpeed())
    {
        return false;
    }

    return city->SetGameSpeed(speedLevel);
}

bool SwitchCityView(cISC3WinCityView* winCityView, int32_t targetViewId)
{
    if (!winCityView)
    {
        return false;
    }

    cISC3CityView* const currentView = winCityView->GetCurrentView();
    if (!currentView)
    {
        return false;
    }

    cIGZMessageServerPtr msgServer;
    if (!msgServer)
    {
        return false;
    }

    // Preserve the player's surface visibility flags when returning to surface; use default flags
    // for underground views matching retail SpCityWindow / NwTool behavior.
    const uint32_t viewFlags = (targetViewId == kCityViewSurface)
        ? currentView->GetCityViewFlags()
        : kCityViewDefaultFlagsRequest;

    const cGZMessage msg(
        kWnMsgSetCityViewParams,
        static_cast<uint32_t>(targetViewId),
        viewFlags,
        1);
    return msgServer->MessagePost(msg, false);
}

} // namespace

bool SC3KActionExecutor::Execute(cISC3App* app, ActionId action, const std::string& feedbackHint)
{
    if (!app || action == ActionId::None || action == ActionId::Block)
    {
        return false;
    }

    cISC3City* const city = app->GetCity();
    cISC3WinCityView* const winCityView = app->GetISC3WinCityView();
    if (!city || !winCityView)
    {
        return false;
    }

    bool ok = false;
    std::string tickerText;

    switch (action)
    {
    case ActionId::PauseToggle:
        if (!city->IsDisasterActive() && city->CanPlayerPauseUnpause())
        {
            const bool wasPaused = city->IsPaused();
            ok = winCityView->DefOnHotKey(NativeHotkeyId::kTogglePause, 0, 0);
            if (ok && !feedbackHint.empty())
            {
                tickerText = wasPaused ? "Simulation Resumed" : "Simulation Paused";
            }
        }
        break;

    case ActionId::SpeedPause:
        if (!city->IsDisasterActive() && city->CanPlayerPauseUnpause())
        {
            if (!city->IsPaused())
            {
                city->Pause();
            }
            ok = true;
            if (!feedbackHint.empty())
            {
                tickerText = "Simulation Paused";
            }
        }
        break;

    case ActionId::SpeedTurtle:
        ok = SetDirectGameSpeed(city, 1);
        tickerText = feedbackHint;
        break;

    case ActionId::SpeedLlama:
        ok = SetDirectGameSpeed(city, 2);
        tickerText = feedbackHint;
        break;

    case ActionId::SpeedCheetah:
        ok = SetDirectGameSpeed(city, 3);
        tickerText = feedbackHint;
        break;

    case ActionId::SpeedSwallow:
        ok = SetDirectGameSpeed(city, 4);
        tickerText = feedbackHint;
        break;

    case ActionId::ViewSurface:
        ok = SwitchCityView(winCityView, kCityViewSurface);
        if (ok && !feedbackHint.empty())
        {
            tickerText = "View: Surface";
        }
        break;

    case ActionId::ViewPipes:
    {
        cISC3CityView* const curView = winCityView->GetCurrentView();
        const int32_t curId = curView ? curView->GetCityViewID() : kCityViewSurface;
        const int32_t nextId = (curId == kCityViewWaterPipes) ? kCityViewSurface : kCityViewWaterPipes;
        ok = SwitchCityView(winCityView, nextId);
        if (ok && !feedbackHint.empty())
        {
            tickerText = (nextId == kCityViewWaterPipes) ? "View: Underground Water Pipes" : "View: Surface";
        }
        break;
    }

    case ActionId::ViewSubway:
    {
        cISC3CityView* const curView = winCityView->GetCurrentView();
        const int32_t curId = curView ? curView->GetCityViewID() : kCityViewSurface;
        const int32_t nextId = (curId == kCityViewSubway) ? kCityViewSurface : kCityViewSubway;
        ok = SwitchCityView(winCityView, nextId);
        if (ok && !feedbackHint.empty())
        {
            tickerText = (nextId == kCityViewSubway) ? "View: Underground Subway" : "View: Surface";
        }
        break;
    }

    case ActionId::ViewCycleUnderground:
    {
        cISC3CityView* const curView = winCityView->GetCurrentView();
        const int32_t curId = curView ? curView->GetCityViewID() : kCityViewSurface;
        int32_t nextId = kCityViewWaterPipes;
        const char* label = "View: Underground Water Pipes";
        if (curId == kCityViewWaterPipes)
        {
            nextId = kCityViewSubway;
            label = "View: Underground Subway";
        }
        else if (curId == kCityViewSubway)
        {
            nextId = kCityViewSurface;
            label = "View: Surface";
        }
        ok = SwitchCityView(winCityView, nextId);
        if (ok && !feedbackHint.empty())
        {
            tickerText = label;
        }
        break;
    }

    case ActionId::CameraGoHome:
        winCityView->CameraGoHome();
        ok = true;
        break;

    default:
    {
        const ActionInfo* info = FindActionById(action);
        if (info && info->nativeHotkeyId != 0)
        {
            ok = winCityView->DefOnHotKey(info->nativeHotkeyId, 0, 0);
            tickerText = feedbackHint;
        }
        break;
    }
    }

    Logger::Get().Verbose("Executed action '" + ActionToName(action) + "' (ok=" + (ok ? "1" : "0") + ").");

    if (ok && !tickerText.empty())
    {
        PostNewsTicker(app, tickerText);
    }

    return ok;
}

bool SC3KActionExecutor::PostNewsTicker(cISC3App* app, const std::string& text)
{
    if (!app || text.empty() || !app->GetCity())
    {
        return false;
    }

    cIGZMessageServerPtr msgServer;
    if (!msgServer)
    {
        return false;
    }

    uint32_t fgColor = 0x5FE0; // Cyan-green fallback in RGB565
    uint32_t bgColor = 0x0000;
    cIGZWinMgrPtr winMgr;
    if (winMgr)
    {
        if (cIGZWin* const mainWin = winMgr->GetMainWindow())
        {
            fgColor = mainWin->MakeFillColor(125, 235, 255);
            bgColor = mainWin->MakeFillColor(0, 0, 0);
        }
    }

    const cRZBaseString gzText(text.data(), text.size());
    SC3NewsMessage newsMsg{};
    newsMsg.result = 0;
    newsMsg.group = 0;
    newsMsg.instance = 0;
    newsMsg.text = const_cast<cRZBaseString*>(&gzText);
    newsMsg.message = cGZMessage(0, 0, 0, 0);

    SC3TickerInfo tickerInfo{};
    tickerInfo.priority = 2;
    tickerInfo.flags = 0;
    tickerInfo.fontColor = fgColor;
    tickerInfo.backgroundColor = bgColor;
    tickerInfo.maxRepeat = 1;

    const cGZMessage postMsg(
        kApMsgCreateNotificationWithTickerInfo,
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&newsMsg)),
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&tickerInfo)),
        0);

    return msgServer->MessageSend(postMsg);
}

void SC3KActionExecutor::ShowDialog(const std::string& caption, const std::string& body, bool warning)
{
    cIGZWinMgrPtr winMgr;
    if (winMgr)
    {
        const cRZBaseString gzBody(body.data(), body.size());
        const cRZBaseString gzCaption(caption.data(), caption.size());
        winMgr->GZMsgBox(gzBody, gzCaption, 0, false, 0);
        return;
    }

    MessageBoxA(
        GetForegroundWindow(),
        body.c_str(),
        caption.c_str(),
        MB_OK | (warning ? MB_ICONWARNING : MB_ICONINFORMATION) | MB_SETFOREGROUND);
}

} // namespace sc3k::hotkeys

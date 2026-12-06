#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace sc3k::hotkeys
{

// Verified retail SC3KU SpCityWindow::DefOnHotKey action IDs.
namespace NativeHotkeyId
{
    inline constexpr uint32_t kResLow = 1;
    inline constexpr uint32_t kResMed = 4;
    inline constexpr uint32_t kResHigh = 5;
    inline constexpr uint32_t kComLow = 6;
    inline constexpr uint32_t kComMed = 7;
    inline constexpr uint32_t kComHigh = 8;
    inline constexpr uint32_t kIndLow = 9;
    inline constexpr uint32_t kIndMed = 10;
    inline constexpr uint32_t kIndHigh = 11;
    inline constexpr uint32_t kDezone = 12;
    inline constexpr uint32_t kPowerLines = 13;
    inline constexpr uint32_t kBusStop = 14;
    inline constexpr uint32_t kRoads = 15;
    inline constexpr uint32_t kRails = 16;
    inline constexpr uint32_t kTrainStation = 17;
    inline constexpr uint32_t kDemolish = 18;
    inline constexpr uint32_t kAdvisors = 19;
    inline constexpr uint32_t kBudget = 20;
    inline constexpr uint32_t kOrdinances = 21;
    inline constexpr uint32_t kDataMaps = 22;
    inline constexpr uint32_t kPolice = 24;
    inline constexpr uint32_t kFire = 25;
    inline constexpr uint32_t kHospital = 26;
    inline constexpr uint32_t kSchool = 27;
    inline constexpr uint32_t kLoadCity = 28;
    inline constexpr uint32_t kNewCity = 29;
    inline constexpr uint32_t kSaveCity = 30;
    inline constexpr uint32_t kSaveCityAs = 31;
    inline constexpr uint32_t kQuit = 33;
    inline constexpr uint32_t kTogglePause = 35;
    inline constexpr uint32_t kSpeedDown = 36;
    inline constexpr uint32_t kSpeedUp = 37;
    inline constexpr uint32_t kCheatDialog = 40;
    inline constexpr uint32_t kZoomIn = 41;
    inline constexpr uint32_t kZoomOut = 42;
    inline constexpr uint32_t kRotateCW = 43;
    inline constexpr uint32_t kRotateCCW = 44;
    inline constexpr uint32_t kToggleUi = 49;
    inline constexpr uint32_t kCenterCursor = 50;
    inline constexpr uint32_t kPowerPlants = 51;
    inline constexpr uint32_t kHighways = 52;
    inline constexpr uint32_t kSubways = 53;
    inline constexpr uint32_t kSubwayStation = 54;
    inline constexpr uint32_t kJail = 55;
    inline constexpr uint32_t kCollege = 56;
    inline constexpr uint32_t kSmallPark = 57;
    inline constexpr uint32_t kLargePark = 58;
    inline constexpr uint32_t kRewards = 59;
    inline constexpr uint32_t kPreferences = 60;
    inline constexpr uint32_t kToggleGrid = 63;
    inline constexpr uint32_t kRealTerrain = 64;
    inline constexpr uint32_t kWaterBuildings = 68;
    inline constexpr uint32_t kWaterPipes = 69;
    inline constexpr uint32_t kTrees = 70;
    inline constexpr uint32_t kSurfaceWater = 71;
    inline constexpr uint32_t kLandmarks = 72;
    inline constexpr uint32_t kNeighbors = 73;
    inline constexpr uint32_t kZoom1 = 75;
    inline constexpr uint32_t kZoom2 = 77;
    inline constexpr uint32_t kZoom3 = 79;
    inline constexpr uint32_t kZoom4 = 81;
    inline constexpr uint32_t kZoom5 = 83;
    inline constexpr uint32_t kCancelTool = 85;
    inline constexpr uint32_t kStarterTown = 87;
    inline constexpr uint32_t kLandfill = 93;
    inline constexpr uint32_t kLayers = 94;
    inline constexpr uint32_t kGarbageBuildings = 95;
    inline constexpr uint32_t kViewSnapshots = 113;
    inline constexpr uint32_t kTakeSnapshot = 114;
    inline constexpr uint32_t kToggleCoords = 115;
} // namespace NativeHotkeyId

enum class ActionId : uint32_t
{
    None = 0,
    Block, // Swallow stock SC3K key without executing an action

    // Speed & Pause
    PauseToggle,
    SpeedPause,
    SpeedTurtle,
    SpeedLlama,
    SpeedCheetah,
    SpeedSwallow,
    SpeedUp,
    SpeedDown,

    // Multi-tier Cycling Actions
    CycleResidential,
    CycleCommercial,
    CycleIndustrial,
    CycleRoads,
    CycleRail,
    CycleUtilities,
    CyclePolice,
    CycleEducation,
    CycleParks,

    // Direct Zoning
    ZoneResLow,
    ZoneResMed,
    ZoneResHigh,
    ZoneComLow,
    ZoneComMed,
    ZoneComHigh,
    ZoneIndLow,
    ZoneIndMed,
    ZoneIndHigh,
    ZoneLandfill,
    Dezone,

    // Demolish & Pointer
    Demolish,
    CancelTool,

    // Transport
    Road,
    Highway,
    BusStop,
    Rail,
    TrainStation,
    Subway,
    SubwayStation,

    // Utilities
    PowerLines,
    PowerPlants,
    WaterPipes,
    WaterBuildings,
    GarbageBuildings,

    // Civic, Recreation & Landscape
    Police,
    Jail,
    Fire,
    Hospital,
    School,
    College,
    SmallPark,
    LargePark,
    Trees,
    SurfaceWater,

    // Views & Camera
    ViewSurface,
    ViewPipes,
    ViewSubway,
    ViewCycleUnderground,
    ToggleGrid,
    ToggleUi,
    ToggleCoords,
    CameraGoHome,
    CenterOnCursor,
    ZoomIn,
    ZoomOut,
    RotateCW,
    RotateCCW,
    Zoom1,
    Zoom2,
    Zoom3,
    Zoom4,
    Zoom5,

    // Windows & Dialogs
    Advisors,
    Budget,
    Ordinances,
    DataMaps,
    Neighbors,
    Landmarks,
    Rewards,
    Layers,
    Preferences,
    CheatDialog,
    Snapshot,
    ViewSnapshots,

    // File & System
    SaveCity,
    SaveCityAs,
    LoadCity,
    NewCity,
    StarterTown,
    RealTerrain,
    Quit,
};

struct ActionInfo
{
    ActionId id;
    const char* name;
    const char* label;
    uint32_t nativeHotkeyId; // 0 if custom-handled (speed jump, view mode, cycle, block)
};

const ActionInfo* FindActionById(ActionId id);
bool ParseActionName(std::string_view name, ActionId& outId);
std::string ActionToName(ActionId id);
std::string ActionToLabel(ActionId id);

// Returns the sequence of single actions for a cycling ActionId (empty if not a cycle action).
std::vector<ActionId> GetCycleSequence(ActionId cycleAction);

} // namespace sc3k::hotkeys

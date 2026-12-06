#include "ActionDefs.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace sc3k::hotkeys
{

namespace
{

constexpr ActionInfo kActions[] = {
    { ActionId::None, "none", "Unbound", 0 },
    { ActionId::Block, "block", "Blocked (Stock Key Disabled)", 0 },

    // Speed & Pause
    { ActionId::PauseToggle, "pause_toggle", "Pause / Resume", NativeHotkeyId::kTogglePause },
    { ActionId::SpeedPause, "speed_pause", "Pause Simulation", 0 },
    { ActionId::SpeedTurtle, "speed_turtle", "Speed: Turtle", 0 },
    { ActionId::SpeedLlama, "speed_llama", "Speed: Llama", 0 },
    { ActionId::SpeedCheetah, "speed_cheetah", "Speed: Cheetah", 0 },
    { ActionId::SpeedSwallow, "speed_swallow", "Speed: African Swallow", 0 },
    { ActionId::SpeedUp, "speed_up", "Increase Speed", NativeHotkeyId::kSpeedUp },
    { ActionId::SpeedDown, "speed_down", "Decrease Speed", NativeHotkeyId::kSpeedDown },

    // Smart Cycling Actions
    { ActionId::CycleResidential, "cycle_residential", "Cycle Residential (Light/Med/Dense)", 0 },
    { ActionId::CycleCommercial, "cycle_commercial", "Cycle Commercial (Light/Med/Dense)", 0 },
    { ActionId::CycleIndustrial, "cycle_industrial", "Cycle Industrial (Light/Med/Dense)", 0 },
    { ActionId::CycleRoads, "cycle_roads", "Cycle Roads (Road/Highway/Bus Stop)", 0 },
    { ActionId::CycleRail, "cycle_rail", "Cycle Rail/Subway", 0 },
    { ActionId::CycleUtilities, "cycle_utilities", "Cycle Utilities (Power/Pipes)", 0 },
    { ActionId::CyclePolice, "cycle_police", "Cycle Police (Station/Jail)", 0 },
    { ActionId::CycleEducation, "cycle_education", "Cycle Education (School/College)", 0 },
    { ActionId::CycleParks, "cycle_parks", "Cycle Parks (Small/Large)", 0 },

    // Direct Zoning
    { ActionId::ZoneResLow, "zone_res_low", "Zone Light Residential", NativeHotkeyId::kResLow },
    { ActionId::ZoneResMed, "zone_res_med", "Zone Medium Residential", NativeHotkeyId::kResMed },
    { ActionId::ZoneResHigh, "zone_res_high", "Zone Dense Residential", NativeHotkeyId::kResHigh },
    { ActionId::ZoneComLow, "zone_com_low", "Zone Light Commercial", NativeHotkeyId::kComLow },
    { ActionId::ZoneComMed, "zone_com_med", "Zone Medium Commercial", NativeHotkeyId::kComMed },
    { ActionId::ZoneComHigh, "zone_com_high", "Zone Dense Commercial", NativeHotkeyId::kComHigh },
    { ActionId::ZoneIndLow, "zone_ind_low", "Zone Light Industrial", NativeHotkeyId::kIndLow },
    { ActionId::ZoneIndMed, "zone_ind_med", "Zone Medium Industrial", NativeHotkeyId::kIndMed },
    { ActionId::ZoneIndHigh, "zone_ind_high", "Zone Dense Industrial", NativeHotkeyId::kIndHigh },
    { ActionId::ZoneLandfill, "zone_landfill", "Zone Landfill", NativeHotkeyId::kLandfill },
    { ActionId::Dezone, "dezone", "Dezone", NativeHotkeyId::kDezone },

    // Demolish & Pointer
    { ActionId::Demolish, "demolish", "Demolish / Bulldoze", NativeHotkeyId::kDemolish },
    { ActionId::CancelTool, "cancel_tool", "Cancel Tool / Pointer", NativeHotkeyId::kCancelTool },

    // Transport
    { ActionId::Road, "road", "Build Road", NativeHotkeyId::kRoads },
    { ActionId::Highway, "highway", "Build Highway", NativeHotkeyId::kHighways },
    { ActionId::BusStop, "bus_stop", "Build Bus Stop", NativeHotkeyId::kBusStop },
    { ActionId::Rail, "rail", "Lay Rail", NativeHotkeyId::kRails },
    { ActionId::TrainStation, "train_station", "Build Train Station", NativeHotkeyId::kTrainStation },
    { ActionId::Subway, "subway", "Lay Subway", NativeHotkeyId::kSubways },
    { ActionId::SubwayStation, "subway_station", "Build Subway Station", NativeHotkeyId::kSubwayStation },

    // Utilities
    { ActionId::PowerLines, "power_lines", "Lay Power Lines", NativeHotkeyId::kPowerLines },
    { ActionId::PowerPlants, "power_plants", "Power Plants Window", NativeHotkeyId::kPowerPlants },
    { ActionId::WaterPipes, "water_pipes", "Lay Water Pipes", NativeHotkeyId::kWaterPipes },
    { ActionId::WaterBuildings, "water_buildings", "Water Structures Window", NativeHotkeyId::kWaterBuildings },
    { ActionId::GarbageBuildings, "garbage_buildings", "Waste Management Window", NativeHotkeyId::kGarbageBuildings },

    // Civic, Recreation & Landscape
    { ActionId::Police, "police", "Build Police Station", NativeHotkeyId::kPolice },
    { ActionId::Jail, "jail", "Build Jail", NativeHotkeyId::kJail },
    { ActionId::Fire, "fire", "Build Fire Station", NativeHotkeyId::kFire },
    { ActionId::Hospital, "hospital", "Build Hospital", NativeHotkeyId::kHospital },
    { ActionId::School, "school", "Build School", NativeHotkeyId::kSchool },
    { ActionId::College, "college", "Build College", NativeHotkeyId::kCollege },
    { ActionId::SmallPark, "small_park", "Build Small Park", NativeHotkeyId::kSmallPark },
    { ActionId::LargePark, "large_park", "Build Large Park", NativeHotkeyId::kLargePark },
    { ActionId::Trees, "trees", "Plant Trees", NativeHotkeyId::kTrees },
    { ActionId::SurfaceWater, "surface_water", "Create Surface Water", NativeHotkeyId::kSurfaceWater },

    // Views & Camera
    { ActionId::ViewSurface, "view_surface", "Surface View", 0 },
    { ActionId::ViewPipes, "view_pipes", "Toggle Underground Pipes View", 0 },
    { ActionId::ViewSubway, "view_subway", "Toggle Underground Subway View", 0 },
    { ActionId::ViewCycleUnderground, "view_cycle_underground", "Cycle Surface / Pipes / Subway View", 0 },
    { ActionId::ToggleGrid, "toggle_grid", "Toggle Terrain Grid", NativeHotkeyId::kToggleGrid },
    { ActionId::ToggleUi, "toggle_ui", "Toggle UI Panels", NativeHotkeyId::kToggleUi },
    { ActionId::ToggleCoords, "toggle_coords", "Toggle Cell Coordinates", NativeHotkeyId::kToggleCoords },
    { ActionId::CameraGoHome, "camera_go_home", "Center on City Home", 0 },
    { ActionId::CenterOnCursor, "center_on_cursor", "Center View on Cursor", NativeHotkeyId::kCenterCursor },
    { ActionId::ZoomIn, "zoom_in", "Zoom In", NativeHotkeyId::kZoomIn },
    { ActionId::ZoomOut, "zoom_out", "Zoom Out", NativeHotkeyId::kZoomOut },
    { ActionId::RotateCW, "rotate_cw", "Rotate Clockwise", NativeHotkeyId::kRotateCW },
    { ActionId::RotateCCW, "rotate_ccw", "Rotate Counter-Clockwise", NativeHotkeyId::kRotateCCW },
    { ActionId::Zoom1, "zoom_1", "Zoom Level 1 (Furthest)", NativeHotkeyId::kZoom1 },
    { ActionId::Zoom2, "zoom_2", "Zoom Level 2", NativeHotkeyId::kZoom2 },
    { ActionId::Zoom3, "zoom_3", "Zoom Level 3", NativeHotkeyId::kZoom3 },
    { ActionId::Zoom4, "zoom_4", "Zoom Level 4", NativeHotkeyId::kZoom4 },
    { ActionId::Zoom5, "zoom_5", "Zoom Level 5 (Closest)", NativeHotkeyId::kZoom5 },

    // Windows & Dialogs
    { ActionId::Advisors, "advisors", "Meet Advisors", NativeHotkeyId::kAdvisors },
    { ActionId::Budget, "budget", "Budget Window", NativeHotkeyId::kBudget },
    { ActionId::Ordinances, "ordinances", "Ordinances Window", NativeHotkeyId::kOrdinances },
    { ActionId::DataMaps, "data_maps", "Data Maps Window", NativeHotkeyId::kDataMaps },
    { ActionId::Neighbors, "neighbors", "Neighbors Window", NativeHotkeyId::kNeighbors },
    { ActionId::Landmarks, "landmarks", "Landmarks Window", NativeHotkeyId::kLandmarks },
    { ActionId::Rewards, "rewards", "Rewards & Opportunities", NativeHotkeyId::kRewards },
    { ActionId::Layers, "layers", "City Layers Window", NativeHotkeyId::kLayers },
    { ActionId::Preferences, "preferences", "Preferences Window", NativeHotkeyId::kPreferences },
    { ActionId::CheatDialog, "cheat_dialog", "Cheat Code Prompt", NativeHotkeyId::kCheatDialog },
    { ActionId::Snapshot, "snapshot", "Take Snapshot", NativeHotkeyId::kTakeSnapshot },
    { ActionId::ViewSnapshots, "view_snapshots", "View Snapshots", NativeHotkeyId::kViewSnapshots },

    // File & System
    { ActionId::SaveCity, "save_city", "Save City", NativeHotkeyId::kSaveCity },
    { ActionId::SaveCityAs, "save_city_as", "Save City As...", NativeHotkeyId::kSaveCityAs },
    { ActionId::LoadCity, "load_city", "Load Saved City", NativeHotkeyId::kLoadCity },
    { ActionId::NewCity, "new_city", "Start New City", NativeHotkeyId::kNewCity },
    { ActionId::StarterTown, "starter_town", "Load Starter Town", NativeHotkeyId::kStarterTown },
    { ActionId::RealTerrain, "real_terrain", "Load Real City Terrain", NativeHotkeyId::kRealTerrain },
    { ActionId::Quit, "quit", "Exit Game", NativeHotkeyId::kQuit },
};

std::string NormalizeName(std::string_view raw)
{
    std::string out;
    out.reserve(raw.size());
    for (unsigned char c : raw)
    {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {
            continue;
        }
        if (c == '-')
        {
            out.push_back('_');
        }
        else
        {
            out.push_back(static_cast<char>(std::tolower(c)));
        }
    }
    return out;
}

} // namespace

const ActionInfo* FindActionById(ActionId id)
{
    for (const auto& info : kActions)
    {
        if (info.id == id)
        {
            return &info;
        }
    }
    return nullptr;
}

bool ParseActionName(std::string_view name, ActionId& outId)
{
    const std::string norm = NormalizeName(name);
    if (norm.empty())
    {
        return false;
    }

    // Friendly aliases
    if (norm == "unbind" || norm == "clear" || norm == "disabled")
    {
        outId = ActionId::None;
        return true;
    }
    if (norm == "swallow" || norm == "block_key")
    {
        outId = ActionId::Block;
        return true;
    }
    if (norm == "pause" || norm == "toggle_pause")
    {
        outId = ActionId::PauseToggle;
        return true;
    }
    if (norm == "bulldoze" || norm == "bulldozer")
    {
        outId = ActionId::Demolish;
        return true;
    }
    if (norm == "pointer" || norm == "cancel")
    {
        outId = ActionId::CancelTool;
        return true;
    }
    if (norm == "save" || norm == "quicksave" || norm == "quick_save")
    {
        outId = ActionId::SaveCity;
        return true;
    }
    if (norm == "pipes")
    {
        outId = ActionId::WaterPipes;
        return true;
    }
    if (norm == "power")
    {
        outId = ActionId::PowerLines;
        return true;
    }
    if (norm == "grid")
    {
        outId = ActionId::ToggleGrid;
        return true;
    }
    if (norm == "underground")
    {
        outId = ActionId::ViewCycleUnderground;
        return true;
    }

    for (const auto& info : kActions)
    {
        if (norm == info.name)
        {
            outId = info.id;
            return true;
        }
    }
    return false;
}

std::string ActionToName(ActionId id)
{
    if (const ActionInfo* info = FindActionById(id))
    {
        return info->name;
    }
    return "none";
}

std::string ActionToLabel(ActionId id)
{
    if (const ActionInfo* info = FindActionById(id))
    {
        return info->label;
    }
    return "Unknown";
}

std::vector<ActionId> GetCycleSequence(ActionId cycleAction)
{
    switch (cycleAction)
    {
    case ActionId::CycleResidential:
        return { ActionId::ZoneResLow, ActionId::ZoneResMed, ActionId::ZoneResHigh };
    case ActionId::CycleCommercial:
        return { ActionId::ZoneComLow, ActionId::ZoneComMed, ActionId::ZoneComHigh };
    case ActionId::CycleIndustrial:
        return { ActionId::ZoneIndLow, ActionId::ZoneIndMed, ActionId::ZoneIndHigh };
    case ActionId::CycleRoads:
        return { ActionId::Road, ActionId::Highway, ActionId::BusStop };
    case ActionId::CycleRail:
        return { ActionId::Rail, ActionId::TrainStation, ActionId::Subway, ActionId::SubwayStation };
    case ActionId::CycleUtilities:
        return { ActionId::PowerLines, ActionId::WaterPipes };
    case ActionId::CyclePolice:
        return { ActionId::Police, ActionId::Jail };
    case ActionId::CycleEducation:
        return { ActionId::School, ActionId::College };
    case ActionId::CycleParks:
        return { ActionId::SmallPark, ActionId::LargePark };
    default:
        return {};
    }
}

} // namespace sc3k::hotkeys

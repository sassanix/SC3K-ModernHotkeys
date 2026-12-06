#pragma once

#include <filesystem>

namespace sc3k::hotkeys
{

class PluginPaths
{
public:
    static bool Initialize();

    static const std::filesystem::path& DllDirectory();
    static const std::filesystem::path& DataDirectory();
    static const std::filesystem::path& SettingsFile();
    static const std::filesystem::path& LogFile();
};

} // namespace sc3k::hotkeys

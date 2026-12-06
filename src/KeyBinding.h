#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace sc3k::hotkeys
{

// Platform-independent Win32 VK_* constants (so parser & router compile and test on Linux too).
namespace KeyCode
{
    inline constexpr uint32_t kMouse4 = 0x05; // VK_XBUTTON1
    inline constexpr uint32_t kMouse5 = 0x06; // VK_XBUTTON2
    inline constexpr uint32_t kBackspace = 0x08;
    inline constexpr uint32_t kTab = 0x09;
    inline constexpr uint32_t kEnter = 0x0D;
    inline constexpr uint32_t kEscape = 0x1B;
    inline constexpr uint32_t kSpace = 0x20;
    inline constexpr uint32_t kPageUp = 0x21;
    inline constexpr uint32_t kPageDown = 0x22;
    inline constexpr uint32_t kEnd = 0x23;
    inline constexpr uint32_t kHome = 0x24;
    inline constexpr uint32_t kLeft = 0x25;
    inline constexpr uint32_t kUp = 0x26;
    inline constexpr uint32_t kRight = 0x27;
    inline constexpr uint32_t kDown = 0x28;
    inline constexpr uint32_t kInsert = 0x2D;
    inline constexpr uint32_t kDelete = 0x2E;
    inline constexpr uint32_t kNumpad0 = 0x60;
    inline constexpr uint32_t kNumpad9 = 0x69;
    inline constexpr uint32_t kF1 = 0x70;
    inline constexpr uint32_t kF2 = 0x71;
    inline constexpr uint32_t kF3 = 0x72;
    inline constexpr uint32_t kF4 = 0x73;
    inline constexpr uint32_t kF5 = 0x74;
    inline constexpr uint32_t kF6 = 0x75;
    inline constexpr uint32_t kF7 = 0x76;
    inline constexpr uint32_t kF8 = 0x77;
    inline constexpr uint32_t kF9 = 0x78;
    inline constexpr uint32_t kF10 = 0x79;
    inline constexpr uint32_t kF11 = 0x7A;
    inline constexpr uint32_t kF12 = 0x7B;
    inline constexpr uint32_t kSemicolon = 0xBA;    // VK_OEM_1
    inline constexpr uint32_t kEquals = 0xBB;       // VK_OEM_PLUS
    inline constexpr uint32_t kComma = 0xBC;        // VK_OEM_COMMA
    inline constexpr uint32_t kMinus = 0xBD;        // VK_OEM_MINUS
    inline constexpr uint32_t kPeriod = 0xBE;       // VK_OEM_PERIOD
    inline constexpr uint32_t kSlash = 0xBF;        // VK_OEM_2
    inline constexpr uint32_t kBacktick = 0xC0;     // VK_OEM_3
    inline constexpr uint32_t kLeftBracket = 0xDB;  // VK_OEM_4
    inline constexpr uint32_t kBackslash = 0xDC;    // VK_OEM_5
    inline constexpr uint32_t kRightBracket = 0xDD; // VK_OEM_6
    inline constexpr uint32_t kApostrophe = 0xDE;   // VK_OEM_7
} // namespace KeyCode

enum ModMask : uint8_t
{
    kModNone = 0,
    kModCtrl = 1 << 0,
    kModShift = 1 << 1,
    kModAlt = 1 << 2,
};

struct KeyCombo
{
    uint32_t vk = 0;
    uint8_t mods = kModNone;

    bool IsValid() const { return vk != 0; }
    bool IsMouseButton() const { return vk == KeyCode::kMouse4 || vk == KeyCode::kMouse5; }

    bool operator==(const KeyCombo& other) const
    {
        return vk == other.vk && mods == other.mods;
    }

    bool operator<(const KeyCombo& other) const
    {
        if (vk != other.vk)
        {
            return vk < other.vk;
        }
        return mods < other.mods;
    }

    std::string ToString() const;
    static bool Parse(std::string_view text, KeyCombo& outCombo);
};

} // namespace sc3k::hotkeys

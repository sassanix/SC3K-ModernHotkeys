#include "KeyBinding.h"

#include <algorithm>
#include <cctype>
#include <vector>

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

bool ParseSingleKey(std::string_view token, uint32_t& outVk)
{
    const std::string key = ToLower(Trim(token));
    if (key.empty())
    {
        return false;
    }

    // Single ASCII letter A-Z or digit 0-9
    if (key.size() == 1)
    {
        const unsigned char c = static_cast<unsigned char>(key[0]);
        if (c >= 'a' && c <= 'z')
        {
            outVk = static_cast<uint32_t>('A' + (c - 'a'));
            return true;
        }
        if (c >= '0' && c <= '9')
        {
            outVk = static_cast<uint32_t>(c);
            return true;
        }
        switch (c)
        {
        case '`': case '~': outVk = KeyCode::kBacktick; return true;
        case '-': outVk = KeyCode::kMinus; return true;
        case '=': outVk = KeyCode::kEquals; return true;
        case '[': outVk = KeyCode::kLeftBracket; return true;
        case ']': outVk = KeyCode::kRightBracket; return true;
        case '\\': outVk = KeyCode::kBackslash; return true;
        case ';': outVk = KeyCode::kSemicolon; return true;
        case '\'': outVk = KeyCode::kApostrophe; return true;
        case ',': outVk = KeyCode::kComma; return true;
        case '.': outVk = KeyCode::kPeriod; return true;
        case '/': outVk = KeyCode::kSlash; return true;
        default: break;
        }
    }

    // Function keys F1-F12
    if (key.size() >= 2 && key[0] == 'f')
    {
        bool allDigits = true;
        for (size_t i = 1; i < key.size(); ++i)
        {
            if (!std::isdigit(static_cast<unsigned char>(key[i])))
            {
                allDigits = false;
                break;
            }
        }
        if (allDigits)
        {
            const int n = std::atoi(key.c_str() + 1);
            if (n >= 1 && n <= 12)
            {
                outVk = KeyCode::kF1 + static_cast<uint32_t>(n - 1);
                return true;
            }
        }
    }

    // Numpad0-Numpad9
    if (key.rfind("numpad", 0) == 0 && key.size() == 7 && key[6] >= '0' && key[6] <= '9')
    {
        outVk = KeyCode::kNumpad0 + static_cast<uint32_t>(key[6] - '0');
        return true;
    }

    if (key == "space" || key == "spacebar") { outVk = KeyCode::kSpace; return true; }
    if (key == "tab") { outVk = KeyCode::kTab; return true; }
    if (key == "enter" || key == "return") { outVk = KeyCode::kEnter; return true; }
    if (key == "esc" || key == "escape") { outVk = KeyCode::kEscape; return true; }
    if (key == "backspace" || key == "bs") { outVk = KeyCode::kBackspace; return true; }
    if (key == "insert" || key == "ins") { outVk = KeyCode::kInsert; return true; }
    if (key == "delete" || key == "del") { outVk = KeyCode::kDelete; return true; }
    if (key == "home") { outVk = KeyCode::kHome; return true; }
    if (key == "end") { outVk = KeyCode::kEnd; return true; }
    if (key == "pageup" || key == "pgup") { outVk = KeyCode::kPageUp; return true; }
    if (key == "pagedown" || key == "pgdn") { outVk = KeyCode::kPageDown; return true; }
    if (key == "left") { outVk = KeyCode::kLeft; return true; }
    if (key == "up") { outVk = KeyCode::kUp; return true; }
    if (key == "right") { outVk = KeyCode::kRight; return true; }
    if (key == "down") { outVk = KeyCode::kDown; return true; }
    if (key == "backtick" || key == "grave" || key == "tilde") { outVk = KeyCode::kBacktick; return true; }
    if (key == "minus") { outVk = KeyCode::kMinus; return true; }
    if (key == "equals" || key == "plus") { outVk = KeyCode::kEquals; return true; }
    if (key == "leftbracket" || key == "lbracket") { outVk = KeyCode::kLeftBracket; return true; }
    if (key == "rightbracket" || key == "rbracket") { outVk = KeyCode::kRightBracket; return true; }
    if (key == "backslash") { outVk = KeyCode::kBackslash; return true; }
    if (key == "semicolon") { outVk = KeyCode::kSemicolon; return true; }
    if (key == "apostrophe" || key == "quote") { outVk = KeyCode::kApostrophe; return true; }
    if (key == "comma") { outVk = KeyCode::kComma; return true; }
    if (key == "period" || key == "dot") { outVk = KeyCode::kPeriod; return true; }
    if (key == "slash") { outVk = KeyCode::kSlash; return true; }
    if (key == "mouse4" || key == "xbutton1" || key == "mb4") { outVk = KeyCode::kMouse4; return true; }
    if (key == "mouse5" || key == "xbutton2" || key == "mb5") { outVk = KeyCode::kMouse5; return true; }

    return false;
}

std::string KeyCodeToString(uint32_t vk)
{
    if (vk >= 'A' && vk <= 'Z')
    {
        return std::string(1, static_cast<char>(vk));
    }
    if (vk >= '0' && vk <= '9')
    {
        return std::string(1, static_cast<char>(vk));
    }
    if (vk >= KeyCode::kF1 && vk <= KeyCode::kF12)
    {
        return "F" + std::to_string(1 + (vk - KeyCode::kF1));
    }
    if (vk >= KeyCode::kNumpad0 && vk <= KeyCode::kNumpad9)
    {
        return "Numpad" + std::to_string(vk - KeyCode::kNumpad0);
    }

    switch (vk)
    {
    case KeyCode::kSpace: return "Space";
    case KeyCode::kTab: return "Tab";
    case KeyCode::kEnter: return "Enter";
    case KeyCode::kEscape: return "Escape";
    case KeyCode::kBackspace: return "Backspace";
    case KeyCode::kInsert: return "Insert";
    case KeyCode::kDelete: return "Delete";
    case KeyCode::kHome: return "Home";
    case KeyCode::kEnd: return "End";
    case KeyCode::kPageUp: return "PageUp";
    case KeyCode::kPageDown: return "PageDown";
    case KeyCode::kLeft: return "Left";
    case KeyCode::kUp: return "Up";
    case KeyCode::kRight: return "Right";
    case KeyCode::kDown: return "Down";
    case KeyCode::kBacktick: return "Backtick";
    case KeyCode::kMinus: return "Minus";
    case KeyCode::kEquals: return "Equals";
    case KeyCode::kLeftBracket: return "LeftBracket";
    case KeyCode::kRightBracket: return "RightBracket";
    case KeyCode::kBackslash: return "Backslash";
    case KeyCode::kSemicolon: return "Semicolon";
    case KeyCode::kApostrophe: return "Apostrophe";
    case KeyCode::kComma: return "Comma";
    case KeyCode::kPeriod: return "Period";
    case KeyCode::kSlash: return "Slash";
    case KeyCode::kMouse4: return "Mouse4";
    case KeyCode::kMouse5: return "Mouse5";
    default: return "Key(0x" + std::to_string(vk) + ")";
    }
}

} // namespace

bool KeyCombo::Parse(std::string_view text, KeyCombo& outCombo)
{
    const std::string trimmed = Trim(text);
    if (trimmed.empty())
    {
        return false;
    }

    std::vector<std::string> parts;
    size_t start = 0;
    while (start <= trimmed.size())
    {
        const size_t plus = trimmed.find('+', start);
        if (plus == std::string::npos)
        {
            parts.push_back(Trim(trimmed.substr(start)));
            break;
        }
        parts.push_back(Trim(trimmed.substr(start, plus - start)));
        start = plus + 1;
    }

    if (parts.empty())
    {
        return false;
    }

    uint8_t mods = kModNone;
    for (size_t i = 0; i + 1 < parts.size(); ++i)
    {
        const std::string mod = ToLower(parts[i]);
        if (mod == "ctrl" || mod == "control")
        {
            mods |= kModCtrl;
        }
        else if (mod == "shift")
        {
            mods |= kModShift;
        }
        else if (mod == "alt")
        {
            mods |= kModAlt;
        }
        else
        {
            return false;
        }
    }

    uint32_t vk = 0;
    if (!ParseSingleKey(parts.back(), vk))
    {
        return false;
    }

    outCombo.vk = vk;
    outCombo.mods = mods;
    return true;
}

std::string KeyCombo::ToString() const
{
    std::string out;
    if (mods & kModCtrl) out += "Ctrl+";
    if (mods & kModShift) out += "Shift+";
    if (mods & kModAlt) out += "Alt+";
    out += KeyCodeToString(vk);
    return out;
}

} // namespace sc3k::hotkeys

#pragma once

#include "ActionDefs.h"

#include <string>

class cISC3App;

namespace sc3k::hotkeys
{

// Executes concrete ActionIds inside SimCity 3000 Unlimited via GZCOM interfaces,
// plus posts optional News Ticker feedback and modal dialogs.
class SC3KActionExecutor
{
public:
    static bool Execute(cISC3App* app, ActionId action, const std::string& feedbackHint);

    static bool PostNewsTicker(cISC3App* app, const std::string& text);
    static void ShowDialog(const std::string& caption, const std::string& body, bool warning = false);
};

} // namespace sc3k::hotkeys

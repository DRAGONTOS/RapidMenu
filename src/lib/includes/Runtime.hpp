#pragma once
#include <rapidmenu/rapidmenu.hpp>
#include <sol/sol.hpp>

void registerRuntime(sol::state &lua,
                     const rapidmenu::MenuOptions &options = {});
bool runActions(sol::state &lua, const rapidmenu::MenuOptions &options = {});

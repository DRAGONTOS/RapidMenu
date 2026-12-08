#pragma once
#include <sol/sol.hpp>
#include <rapidmenu/rapidmenu.hpp>

void registerRuntime(sol::state &lua, const rapidmenu::MenuOptions &options = {});
bool runActions(sol::state &lua, const rapidmenu::MenuOptions &options = {});

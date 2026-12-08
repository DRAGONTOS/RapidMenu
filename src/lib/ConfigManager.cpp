#include "includes/ConfigManager.hpp"
#include "includes/Strings.hpp"
#include <expected>
#include <format>
#include <sol/sol.hpp>
#include <string>
#include <string_view>

std::expected<Config, std::string> loadConfig(std::string_view path) {
    sol::state lua;
    lua.open_libraries(sol::lib::base, sol::lib::string, sol::lib::table,
                       sol::lib::math);

  try {
    lua.script_file(std::string{path});
  } catch (const sol::error &e) {
    return std::unexpected(std::format("Invalid config {}: {}", path, e.what()));
}
    Config cfg;

if (sol::optional<sol::table> runner = lua["runner"]) {
    cfg.runner.name    = runner->get_or<std::string>("rname", cfg.runner.name);
    cfg.runner.theme   = runner->get_or<std::string>("rtheme", cfg.runner.theme);
    cfg.runner.command = runner->get_or<std::string>("rcommand", cfg.runner.command);
}

sol::optional<sol::table> actions = lua["actions"];
if (!actions) return std::unexpected("Config has no 'actions' table");
    if (actions->size() == 0)
      return std::unexpected("Config 'actions' is empty (must be an array)");

for (std::size_t i = 1; i <= actions->size(); ++i) {
    sol::table entry = (*actions)[i];
    cfg.actions.push_back(Action{
       .names       = entry.get_or<std::string>("names", ""),
       .description = entry.get_or<std::string>("description", ""),
       .command     = entry.get_or<std::string>("command", ""),       
       });
    }
    return cfg;
}

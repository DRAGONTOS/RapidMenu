#include <rapidmenu/rapidmenu.hpp>

#include "includes/Runtime.hpp"

#include <expected>
#include <format>
#include <sol/sol.hpp>
#include <string>
#include <string_view>
#include <utility>

namespace rapidmenu {
Host::Host(MenuOptions options) : options_(std::move(options)) {
  lua_.open_libraries(sol::lib::base, sol::lib::string, sol::lib::table,
                      sol::lib::math, sol::lib::os, sol::lib::io);
  registerRuntime(lua_, options_);
}

void Host::registerFunction(const std::string &name, sol::function fn) {
  lua_[name] = fn;
}

std::expected<void, std::string> Host::runFile(std::string_view path) {
  try {
    lua_.script_file(std::string{path});
  } catch (const sol::error &e) {
    return std::unexpected(std::format("{}", e.what()));
  }
  runActions(lua_, options_);
  return {};
}

std::expected<void, std::string> runFile(std::string_view path) {
  Host host;
  return host.runFile(path);
}
} // namespace rapidmenu

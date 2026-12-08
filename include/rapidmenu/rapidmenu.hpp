#pragma once

#include <expected>
#include <sol/sol.hpp>
#include <string>
#include <string_view>

namespace rapidmenu {

struct MenuOptions {
  std::string launcher = "rofi -dmenu -p";
  std::string theme;
};

class Host {
public:
  explicit Host(MenuOptions options = {});

  void registerFunction(const std::string &name, sol::function fn);
  sol::state &lua() { return lua_; }
  std::expected<void, std::string> runFile(std::string_view path);

private:
  MenuOptions options_;
  sol::state lua_;
};
std::expected<void, std::string> runFile(std::string_view path);
std::expected<void, std::string> buildExecutable(std::string_view configPath);
} // namespace rapidmenu

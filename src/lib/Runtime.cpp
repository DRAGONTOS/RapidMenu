#include "includes/Runtime.hpp"
#include "includes/utils.hpp"
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <memory>
#include <optional>
#include <string>
#include <sys/wait.h>
#include <tuple>
#include <vector>

namespace {
std::optional<std::string> showMenu(const std::vector<std::string> &items,
                                    const std::string &prompt,
                                    const std::string &launcher,
                                    const std::string &theme) {
  if (items.empty())
    return std::nullopt;

  std::string input;
  for (const auto &i : items) {
    if (!input.empty())
      input += '\n';
    input += i;
  }

  const std::string cmd = std::format("printf '%s' '{}' | {} '{} ' {}", input,
                                      launcher, prompt, theme);
  std::unique_ptr<FILE, FileCloser> p(popen(cmd.c_str(), "r"));
  if (!p)
    return std::nullopt;
  std::string out;
  char buf[256];
  while (std::fgets(buf, sizeof buf, p.get()))
    out += buf;
  std::erase(out, '\n');
  return out.empty() ? std::nullopt : std::optional{out};
}
std::tuple<std::string, int> captureCommand(const std::string &cmd) {
  FILE *pipe = popen(cmd.c_str(), "r");
  if (!pipe)
    return {"", -1};
  std::string out;
  char buf[256];
  while (std::fgets(buf, sizeof buf, pipe))
    out += buf;
  const int status = pclose(pipe);
  return {out, status == -1 ? -1 : WEXITSTATUS(status)};
}
} // namespace

void registerRuntime(sol::state &lua, const rapidmenu::MenuOptions &options) {
  lua.set_function("run", [](const std::string &cmd) {
    const int status = std::system(cmd.c_str());
    return status == -1 ? -1 : WEXITSTATUS(status);
  });
  lua.set_function("capture", &captureCommand);
  lua.set_function("setenv",
                   [](const std::string &key, const std::string &value) {
                     ::setenv(key.c_str(), value.c_str(), 1);
                   });
  lua.set_function(
      "menu",
      [options](sol::this_state ts, sol::table entries,

                sol::optional<std::string> prompt) -> sol::object {
        sol::state_view L(ts);
        std::string launcher = options.launcher, theme = options.theme;
        std::string pname = prompt.value_or(std::string{"Menu"});
        if (sol::optional<sol::table> runner = L["runner"]) {
          launcher = runner->get_or<std::string>("rcommand", launcher);
          theme = runner->get_or<std::string>("rtheme", theme);
        }

        std::vector<std::string> labels;
        for (std::size_t i = 1; i <= entries.size(); ++i) {
          sol::object o = entries[i];
          labels.push_back(o.is<std::string>()
                               ? o.as<std::string>()
                               : o.as<sol::table>().get<std::string>("label"));
        }
        auto sel = showMenu(labels, pname, launcher, theme);
        if (!sel)
          return sol::nil;
        for (std::size_t i = 1; i <= entries.size(); ++i)
          if (labels[i - 1] == *sel)
            return entries[i];
        return sol::nil;
      });
}

bool runActions(sol::state &lua, const rapidmenu::MenuOptions &options) {
  sol::optional<sol::table> actions = lua["actions"];
  if (!actions)
    return false;

  std::string launcher = options.launcher, theme = options.theme,
              pname = "Menu";
  if (sol::optional<sol::table> runner = lua["runner"]) {
    launcher = runner->get_or<std::string>("rcommand", launcher);
    theme = runner->get_or<std::string>("rtheme", theme);
    pname = runner->get_or<std::string>("rname", pname);
  }

  std::vector<std::string> labels;
  for (std::size_t i = 1; i <= actions->size(); ++i) {
    sol::table entry = (*actions)[i];
    labels.push_back(entry.get_or<std::string>("names", ""));
  }

  auto sel = showMenu(labels, pname, launcher, theme);
  if (!sel)
    return true;

  for (std::size_t i = 1; i <= actions->size(); ++i) {
    if (labels[i - 1] != *sel)
      continue;
    sol::table entry = (*actions)[i];
    if (sol::optional<std::string> cmd = entry["command"])
      std::system(cmd->c_str());
    else if (sol::optional<sol::protected_function> fn = entry["run"])
      (*fn)();
    break;
  }
  return true;
}

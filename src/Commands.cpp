#include "includes/Commands.hpp"
#include "includes/ConfigManager.hpp"
#include "includes/Strings.hpp"
#include "includes/utils.hpp"

#include <algorithm>
#include <cctype>
#include <cpptoml.h>
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <print>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace {
    std::filesystem::path homeDir() {
      const char *home = std::getenv("HOME");
      if (!home)
        return {};
      return home;
    }
} 

std::expected<void, std::string> runMenu(std::string_view configPath) {
  try {
    auto config = cpptoml::parse_file(std::string{configPath});

    setenv("LC_CTYPE", "en_US.UTF-8", 1);

    std::vector<std::string> reversedNamesList;

    for (const auto &item : *config) {
      Action a;
      from_toml(*item.second->as_table(), a);
      reversedNamesList.push_back(a.names);
    }

    std::ranges::reverse(reversedNamesList);

    std::string namesList;
    for (const auto &name : reversedNamesList) {
      if (!namesList.empty())
        namesList += '\n';
      namesList += name;
    }

    const auto runner = config->get_table("runner");
    const std::string rname     = runner ? runner->get_as<std::string>("rname").value_or("dashboard:") : "dashboard:";
    const std::string rtheme    = runner ? runner->get_as<std::string>("rtheme").value_or("") : "";
    const std::string rcommand  = runner ? runner->get_as<std::string>("rcommand").value_or("rofi -dmenu -p") : "rofi -dmenu -p";

    const std::string rofiCommand = std::format(
        "printf '%s' '{}' | {} '{} ' {}", namesList, rcommand, rname, rtheme);

    std::unique_ptr<FILE, decltype(&pclose)> rofiProcess(
        popen(rofiCommand.c_str(), "r"), &pclose);
    if (!rofiProcess)
      return std::unexpected("Could not start the menu command");

    std::string userChoice;
    char buffer[256];

    while (std::fgets(buffer, sizeof buffer, rofiProcess.get()))
      userChoice += buffer;
    std::erase(userChoice, '\n');

    for (const auto &item : *config) {
      const auto &table = item.second->as_table();
      if (table->get_as<std::string>("names").value_or("") != userChoice)
        continue;

      Action a;
      from_toml(*table, a);
      const int bashResult = std::system(a.command.c_str());
      std::print("{}", a.description);
      if (bashResult != 0)
        std::println(stderr, "{}{}", invalidvalue, a.command);
    }

    return {};
  } catch (const cpptoml::parse_exception &e) {
    return std::unexpected(std::format("Incorrect config file: {}", e.what()));
  } catch (const std::invalid_argument &e) {
    return std::unexpected(std::format("{}{}", invalidvalue, e.what()));
  }
}

std::expected<void, std::string> buildExecutable(std::string_view configPath) {

  const auto home = homeDir();
  if (home.empty())
    return std::unexpected("HOME is not set");

  const auto binDir = home / ".local" / "bin";
  std::error_code ec;
  std::filesystem::create_directories(binDir, ec);
  if (ec)
    return std::unexpected(
        std::format("cold not create {}; {}", binDir.string(), ec.message()));

  // config
  std::string configFile{configPath};
  while (!std::filesystem::is_regular_file(configFile)) {
    std::print("Invalid config file: {}. Please enter a valid config: ",
               configFile);
    if (!(std::cin >> configFile))
      return std::unexpected("could not read config path");
    clearBuffer();
  }

  // executable
  std::print("What do you want to call your executable?: ");
  std::string exeName;
  if (!(std::cin >> exeName))
    return std::unexpected("could not read executable name");

  clearBuffer();
  std::filesystem::path exePath = binDir / exeName;
  while (std::filesystem::is_regular_file(exePath)) {
    std::print("do you want to overwrite: {}? (y/n) ", exeName);
    std::string answer;
    if (!(std::cin >> answer))
      return std::unexpected("could not read answer");
    clearBuffer();
    std::ranges::transform(answer, answer.begin(), [](unsigned char c) {
      return static_cast<char>(tolower(c));
    });

    if (answer == "y")
      break;
    if (answer != "n")
      continue;

    std::print("what do you want to call ur executable?: ");
    if (!(std::cin >> exeName))
      return std::unexpected("could not read executable name");
    clearBuffer();
    exePath = binDir / exeName;
  }

  std::ofstream script(exePath);
  if (!script)
    return std::unexpected(
        std::format("could not create {}", exePath.string()));
  script << "#!/usr/bin/env bash \n"
         << std::format("RapidMenu -c '{}'\n", configFile);
  script.close();

  std::error_code permEc;
  std::filesystem::permissions(exePath,
                               std::filesystem::perms::owner_exec |
                                   std::filesystem::perms::group_exec |
                                   std::filesystem::perms::others_exec,
                               std::filesystem::perm_options::add, permEc);

  if (permEc)
    return std::unexpected(std::format("Could not make {} executable: {}",
                                       exePath.string(), permEc.message()));
  return {};
}

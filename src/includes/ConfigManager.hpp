#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <expected>
#include <string>
#include <string_view>
#include <vector>

struct Action {
  std::string names;
  std::string description;
  std::string command;

};

struct Runner {
    std::string name    = "dashboard:";
    std::string theme;
    std::string command = "rofi -dmenu -p";
};

struct Config {
    Runner runner;
    std::vector<Action> actions;
};

std::expected<Config, std::string> loadConfig(std::string_view path);

#endif

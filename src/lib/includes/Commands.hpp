#ifndef COMMAND_h
#define COMMAND_h

#include <expected>
#include <string>
#include <string_view>

std::expected<void, std::string> runMenu(std::string_view configPath);
std::expected<void, std::string> buildExecutable(std::string_view configPath);

#endif

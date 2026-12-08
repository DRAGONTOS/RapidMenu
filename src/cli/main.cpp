#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <format>
#include <optional>
#include <print>
#include <rapidmenu/rapidmenu.hpp>
#include <span>
#include <string>
#include <string_view>
#include <system_error>

namespace {
constexpr std::string_view USAGE =
    R"#(usage:  RapidMenu [flags] [<command> [args]]
LISTING COMMANDS:
    -c:           To specify which config to use.
    -b:           Make a executable out of a config.
)#";

struct Flags {
  bool help = false;
  std::optional<std::string> config;  // -c
  std::optional<std::string> install; // -b
};

} // namespace

std::expected<Flags, std::string> parseArgs(std::span<char *const> argv) {
  Flags opts;
  for (std::size_t i = 1; i < argv.size(); ++i) {
    std::string_view arg = argv[i];
    if (arg == "-h" || arg == "--help") {
      opts.help = true;
      continue;
    }
    if (arg == "-c" || arg == "-b") {
      if (i + 1 >= argv.size() || argv[i + 1][0] == '-')
        return std::unexpected(std::format("Missing flag for {}", arg));
      auto &slot = (arg == "-c") ? opts.config : opts.install;
      slot.emplace(argv[++i]);
      continue;
    }
    return std::unexpected(std::format("Unknown flag: {}", arg));
  }
  return opts;
}

int main(int argc, char **argv, char **envp) {
  const char *userHome = getenv("HOME");
  if (!userHome) {
    std::println(stderr, "Userhome is not set");
    return EXIT_FAILURE;
  }

  const std::filesystem::path rapidMenuPath =
      std::filesystem::path(userHome) / ".config" / "RapidMenu";

  std::error_code ec;
  std::filesystem::create_directories(rapidMenuPath, ec);
  if (ec) {
    std::println(stderr, "could not create {}: {}", rapidMenuPath.string(),
                 ec.message());
    return EXIT_FAILURE;
  }

  auto flags = parseArgs({argv, static_cast<std::size_t>(argc)});
  if (!flags) {
    std::println(stderr, "{}\n{}", flags.error(), USAGE);
    return EXIT_FAILURE;
  }
  if (flags->help) {
    std::print("{}", USAGE);
    return EXIT_SUCCESS;
  }

  if (flags->config) {
    if (auto result = rapidmenu::runFile(*flags->config); !result) {
      std::println(stderr, "{}", result.error());
      return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
  }

  std::expected<void, std::string> result;
  if (flags->install)
    result = rapidmenu::buildExecutable(*flags->install);
  else
    result = std::unexpected(std::string{"No command given"});

  if (!result) {
    std::println(stderr, "{}\n{}", result.error(), USAGE);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

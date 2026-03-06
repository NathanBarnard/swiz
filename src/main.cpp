#include "swiz.h"

#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static const char HELP_TEXT[] =
    R"(Usage: swiz [OPTIONS] INPUT OUTPUT MAP...

Swizzle image channels.

Each MAP rule has the form OUT=SRC where:
  OUT  is one of R, G, B, A
  SRC  is one of R, G, B, A, -R, -G, -B, -A, 0, 1

Options:
  -o DIR      Write output files to DIR (directory mode).
  -p GLOB     Filename pattern for directory scanning (default: "*").
  -r          Recursively scan directories.
  -n          Dry run; print planned operations without writing.
  -v          Verbose output.
  -h          Display this help and exit.
  --version   Print version information.

Examples:
  swiz mask.png orm.png R=G G=-A B=R
  swiz in.png out.png R=R G=G B=B
  swiz in.png out.png R=R G=R B=R
  swiz in.png out.png R=R G=G B=B A=1
)";

static bool looks_like_map_rule(const char* arg) {
    return std::strlen(arg) >= 3 && arg[1] == '=';
}

int main(int argc, char* argv[]) {
    swiz::Config cfg;
    std::vector<std::string> positional;
    bool end_of_opts = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if (end_of_opts || arg[0] != '-' || arg.size() < 2 || looks_like_map_rule(arg.c_str())) {
            positional.push_back(arg);
            continue;
        }

        if (arg == "--") {
            end_of_opts = true;
            continue;
        }
        if (arg == "--help") {
            std::cout << HELP_TEXT;
            return 0;
        }
        if (arg == "--version") {
            std::cout << "swiz " << swiz::VERSION << "\n";
            return 0;
        }
        if (arg[1] == '-') {
            std::cerr << "swiz: unknown option '" << arg << "'\n";
            return static_cast<int>(swiz::ExitCode::InvalidUsage);
        }

        for (size_t j = 1; j < arg.size(); ++j) {
            char c = arg[j];
            switch (c) {
            case 'h':
                std::cout << HELP_TEXT;
                return 0;
            case 'v':
                cfg.verbose = true;
                break;
            case 'n':
                cfg.dry_run = true;
                break;
            case 'r':
                cfg.recursive = true;
                break;
            case 'o':
                if (j + 1 < arg.size()) {
                    cfg.output_dir = arg.substr(j + 1);
                }
                else if (i + 1 < argc) {
                    cfg.output_dir = argv[++i];
                }
                else {
                    std::cerr << "swiz: -o requires an argument\n";
                    return static_cast<int>(swiz::ExitCode::InvalidUsage);
                }
                goto next_arg;
            case 'p':
                if (j + 1 < arg.size()) {
                    cfg.pattern = arg.substr(j + 1);
                }
                else if (i + 1 < argc) {
                    cfg.pattern = argv[++i];
                }
                else {
                    std::cerr << "swiz: -p requires an argument\n";
                    return static_cast<int>(swiz::ExitCode::InvalidUsage);
                }
                goto next_arg;
            default:
                std::cerr << "swiz: unknown option '-" << c << "'\n";
                return static_cast<int>(swiz::ExitCode::InvalidUsage);
            }
        }
    next_arg:;
    }

    if (positional.size() < 3) {
        std::cerr << "swiz: expected INPUT OUTPUT MAP...\n"
                  << "Try 'swiz -h' for more information.\n";
        return static_cast<int>(swiz::ExitCode::InvalidUsage);
    }

    cfg.input = positional[0];
    cfg.output = positional[1];

    for (size_t i = 2; i < positional.size(); ++i) {
        swiz::ChannelMap m{};
        swiz::ExitCode rc = swiz::parse_map_rule(positional[i], m);
        if (rc != swiz::ExitCode::Success) {
            return static_cast<int>(rc);
        }
        cfg.maps.push_back(m);
    }

    {
        swiz::ExitCode rc = swiz::validate_maps(cfg.maps);
        if (rc != swiz::ExitCode::Success) {
            return static_cast<int>(rc);
        }
    }

    if (fs::is_directory(cfg.input)) {
        swiz::ExitCode rc = swiz::process_directory(cfg);
        return static_cast<int>(rc);
    }

    swiz::ExitCode rc =
        swiz::process_file(cfg.input, cfg.output, cfg.maps, cfg.dry_run, cfg.verbose);
    return static_cast<int>(rc);
}

#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace swiz {

constexpr const char* VERSION = "0.1.0";

enum class ExitCode : int {
    Success = 0,
    GeneralError = 1,
    InvalidUsage = 2,
    FileIOError = 3,
};

enum class SourceKind {
    Copy,
    Invert,
    Zero,
    One,
};

struct ChannelMap {
    int out_index;
    SourceKind kind;
    int src_index; // only meaningful for Copy / Invert
};

struct Config {
    std::filesystem::path input;
    std::filesystem::path output;
    std::vector<ChannelMap> maps;
    std::string output_dir;
    std::string pattern = "*";
    bool recursive = false;
    bool dry_run = false;
    bool verbose = false;
};

// Parse a single "OUT=SRC" map rule. Returns ExitCode::Success on success.
// On failure, writes to stderr and returns an error code.
ExitCode parse_map_rule(const std::string& rule, ChannelMap& out);

// Validate the full set of map rules (no duplicate outputs, at least one rule).
ExitCode validate_maps(const std::vector<ChannelMap>& maps);

// Process a single image file according to the channel maps.
ExitCode process_file(
    const std::filesystem::path& input,
    const std::filesystem::path& output,
    const std::vector<ChannelMap>& maps,
    bool dry_run,
    bool verbose
);

// Process a directory of images.
ExitCode process_directory(const Config& cfg);

// Simple glob/wildcard matcher (supports * and ?).
bool glob_match(const std::string& pattern, const std::string& str);

} // namespace swiz

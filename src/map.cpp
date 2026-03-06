#include "swiz.h"

#include <iostream>
#include <set>

namespace swiz {

static int channel_index(char c) {
    switch (c) {
    case 'R':
    case 'r':
        return 0;
    case 'G':
    case 'g':
        return 1;
    case 'B':
    case 'b':
        return 2;
    case 'A':
    case 'a':
        return 3;
    default:
        return -1;
    }
}

ExitCode parse_map_rule(const std::string& rule, ChannelMap& out) {
    auto eq = rule.find('=');
    if (eq == std::string::npos || eq == 0 || eq + 1 >= rule.size()) {
        std::cerr << "swiz: invalid map rule '" << rule << "'\n";
        return ExitCode::InvalidUsage;
    }

    std::string lhs = rule.substr(0, eq);
    std::string rhs = rule.substr(eq + 1);

    if (lhs.size() != 1) {
        std::cerr << "swiz: invalid output channel '" << lhs << "'\n";
        return ExitCode::InvalidUsage;
    }

    int out_idx = channel_index(lhs[0]);
    if (out_idx < 0) {
        std::cerr << "swiz: unknown output channel '" << lhs << "'\n";
        return ExitCode::InvalidUsage;
    }

    out.out_index = out_idx;

    if (rhs == "0") {
        out.kind = SourceKind::Zero;
        out.src_index = 0;
    }
    else if (rhs == "1") {
        out.kind = SourceKind::One;
        out.src_index = 0;
    }
    else if (rhs.size() == 1) {
        int idx = channel_index(rhs[0]);
        if (idx < 0) {
            std::cerr << "swiz: unknown source channel '" << rhs << "'\n";
            return ExitCode::InvalidUsage;
        }
        out.kind = SourceKind::Copy;
        out.src_index = idx;
    }
    else if (rhs.size() == 2 && rhs[0] == '-') {
        int idx = channel_index(rhs[1]);
        if (idx < 0) {
            std::cerr << "swiz: unknown source channel '-" << rhs[1] << "'\n";
            return ExitCode::InvalidUsage;
        }
        out.kind = SourceKind::Invert;
        out.src_index = idx;
    }
    else {
        std::cerr << "swiz: invalid source '" << rhs << "'\n";
        return ExitCode::InvalidUsage;
    }

    return ExitCode::Success;
}

ExitCode validate_maps(const std::vector<ChannelMap>& maps) {
    if (maps.empty()) {
        std::cerr << "swiz: at least one map rule is required\n";
        return ExitCode::InvalidUsage;
    }
    if (maps.size() > 4) {
        std::cerr << "swiz: too many map rules (max 4)\n";
        return ExitCode::InvalidUsage;
    }

    std::set<int> seen;
    for (auto& m : maps) {
        if (!seen.insert(m.out_index).second) {
            static const char* names[] = {"R", "G", "B", "A"};
            std::cerr << "swiz: duplicate output channel '" << names[m.out_index] << "'\n";
            return ExitCode::InvalidUsage;
        }
    }
    return ExitCode::Success;
}

} // namespace swiz

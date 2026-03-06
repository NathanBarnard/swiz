#include "stb_image.h"
#include "stb_image_write.h"
#include "swiz.h"

#include <algorithm>
#include <chrono>
#include <iostream>

namespace fs = std::filesystem;

namespace swiz {

enum class ImageFormat {
    PNG,
    JPG,
    BMP,
    TGA,
    Unknown
};

static ImageFormat format_from_extension(const fs::path& p) {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return std::tolower(c);
    });

    if (ext == ".png") {
        return ImageFormat::PNG;
    }
    if (ext == ".jpg" || ext == ".jpeg") {
        return ImageFormat::JPG;
    }
    if (ext == ".bmp") {
        return ImageFormat::BMP;
    }
    if (ext == ".tga") {
        return ImageFormat::TGA;
    }
    return ImageFormat::Unknown;
}

ExitCode process_file(
    const fs::path& input,
    const fs::path& output,
    const std::vector<ChannelMap>& maps,
    bool dry_run,
    bool verbose
) {
    using clock = std::chrono::high_resolution_clock;

    if (verbose || dry_run) {
        std::cout << input.string() << " -> " << output.string() << "\n";
    }
    if (dry_run) {
        return ExitCode::Success;
    }

    auto t_load_start = clock::now();

    int w, h, channels_in_file;
    unsigned char* data = stbi_load(input.string().c_str(), &w, &h, &channels_in_file, 4);
    if (!data) {
        std::cerr << "swiz: failed to load '" << input.string() << "': " << stbi_failure_reason()
                  << "\n";
        return ExitCode::FileIOError;
    }

    auto t_load_end = clock::now();

    int out_channels = static_cast<int>(maps.size());
    std::vector<unsigned char> out_buf(static_cast<size_t>(w) * h * out_channels);

    auto t_remap_start = clock::now();

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const unsigned char* src_pixel = data + (y * w + x) * 4;
            unsigned char* dst_pixel = out_buf.data() + (y * w + x) * out_channels;

            for (int c = 0; c < out_channels; ++c) {
                const ChannelMap& m = maps[c];
                switch (m.kind) {
                case SourceKind::Copy:
                    dst_pixel[c] = src_pixel[m.src_index];
                    break;
                case SourceKind::Invert:
                    dst_pixel[c] = 255 - src_pixel[m.src_index];
                    break;
                case SourceKind::Zero:
                    dst_pixel[c] = 0;
                    break;
                case SourceKind::One:
                    dst_pixel[c] = 255;
                    break;
                }
            }
        }
    }

    auto t_remap_end = clock::now();

    stbi_image_free(data);

    auto parent = output.parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        fs::create_directories(parent, ec);
        if (ec) {
            std::cerr << "swiz: cannot create directory '" << parent.string()
                      << "': " << ec.message() << "\n";
            return ExitCode::FileIOError;
        }
    }

    ImageFormat fmt = format_from_extension(output);
    if (fmt == ImageFormat::Unknown) {
        fmt = ImageFormat::PNG;
    }

    auto t_write_start = clock::now();

    int ok = 0;
    switch (fmt) {
    case ImageFormat::PNG:
        ok = stbi_write_png(
            output.string().c_str(), w, h, out_channels, out_buf.data(), w * out_channels
        );
        break;
    case ImageFormat::JPG:
        ok = stbi_write_jpg(output.string().c_str(), w, h, out_channels, out_buf.data(), 95);
        break;
    case ImageFormat::BMP:
        ok = stbi_write_bmp(output.string().c_str(), w, h, out_channels, out_buf.data());
        break;
    case ImageFormat::TGA:
        ok = stbi_write_tga(output.string().c_str(), w, h, out_channels, out_buf.data());
        break;
    default:
        break;
    }

    auto t_write_end = clock::now();

    if (!ok) {
        std::cerr << "swiz: failed to write '" << output.string() << "'\n";
        return ExitCode::FileIOError;
    }

    if (verbose) {
        auto ms = [](auto a, auto b) {
            return std::chrono::duration<double, std::milli>(b - a).count();
        };
        double load_ms = ms(t_load_start, t_load_end);
        double remap_ms = ms(t_remap_start, t_remap_end);
        double write_ms = ms(t_write_start, t_write_end);
        double total_ms = ms(t_load_start, t_write_end);

        std::cout << "  " << w << "x" << h << " (" << channels_in_file << "ch -> " << out_channels
                  << "ch)\n";
        std::cout << "  load: " << load_ms << " ms"
                  << "  remap: " << remap_ms << " ms"
                  << "  write: " << write_ms << " ms"
                  << "  total: " << total_ms << " ms\n";
    }

    return ExitCode::Success;
}

bool glob_match(const std::string& pattern, const std::string& str) {
    size_t pi = 0, si = 0;
    size_t star_p = std::string::npos, star_s = 0;

    while (si < str.size()) {
        if (pi < pattern.size() && (pattern[pi] == '?' || pattern[pi] == str[si])) {
            ++pi;
            ++si;
        }
        else if (pi < pattern.size() && pattern[pi] == '*') {
            star_p = pi++;
            star_s = si;
        }
        else if (star_p != std::string::npos) {
            pi = star_p + 1;
            si = ++star_s;
        }
        else {
            return false;
        }
    }

    while (pi < pattern.size() && pattern[pi] == '*') {
        ++pi;
    }
    return pi == pattern.size();
}

static bool is_image_extension(const fs::path& p) {
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tga" ||
           ext == ".gif" || ext == ".psd" || ext == ".hdr" || ext == ".pic" || ext == ".pnm";
}

ExitCode process_directory(const Config& cfg) {
    if (!fs::is_directory(cfg.input)) {
        std::cerr << "swiz: '" << cfg.input.string() << "' is not a directory\n";
        return ExitCode::InvalidUsage;
    }

    fs::path out_dir = cfg.output;
    if (!cfg.output_dir.empty()) {
        out_dir = cfg.output_dir;
    }

    if (fs::exists(out_dir) && !fs::is_directory(out_dir)) {
        std::cerr << "swiz: output '" << out_dir.string() << "' exists but is not a directory\n";
        return ExitCode::InvalidUsage;
    }

    auto iterate = [&](auto iterator) -> ExitCode {
        ExitCode result = ExitCode::Success;
        for (auto& entry : iterator) {
            if (!entry.is_regular_file()) {
                continue;
            }

            auto rel = fs::relative(entry.path(), cfg.input);
            std::string filename = entry.path().filename().string();

            if (!glob_match(cfg.pattern, filename)) {
                continue;
            }
            if (!is_image_extension(entry.path())) {
                continue;
            }

            fs::path out_path = out_dir / rel;

            ExitCode rc = process_file(entry.path(), out_path, cfg.maps, cfg.dry_run, cfg.verbose);
            if (rc != ExitCode::Success) {
                result = rc;
            }
        }
        return result;
    };

    if (cfg.recursive) {
        return iterate(fs::recursive_directory_iterator(cfg.input));
    }
    else {
        return iterate(fs::directory_iterator(cfg.input));
    }
}

} // namespace swiz

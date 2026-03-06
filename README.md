# swiz

Swizzle image channels from the command line.

```
swiz [OPTIONS] INPUT OUTPUT MAP...
```

swiz reads an image, remaps its channels according to MAP rules, and writes the result. Useful for converting between texture packing conventions (e.g. Unity MaskMap to ORM).

## Building

Requires CMake 3.16+ and a C++17 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Usage

Each MAP rule has the form `OUT=SRC` where:

- `OUT` is one of `R`, `G`, `B`, `A`
- `SRC` is one of `R`, `G`, `B`, `A`, `-R`, `-G`, `-B`, `-A`, `0`, `1`

The `-` prefix inverts the channel (255 - value). `0` and `1` fill with black and white respectively.

Output channel count is determined by the number of MAP rules provided. Channel order follows the order of rules on the command line.

### Examples

Convert a Unity MaskMap to an ORM texture:

```bash
swiz mask.png orm.png R=G G=-A B=R
```

Copy RGB and drop alpha:

```bash
swiz in.png out.png R=R G=G B=B
```

Create grayscale from red channel:

```bash
swiz in.png out.png R=R G=R B=R
```

Set alpha to fully opaque:

```bash
swiz in.png out.png R=R G=G B=B A=1
```

Process a directory of images recursively:

```bash
swiz -r -p "*.png" input_dir/ output_dir/ R=G G=-A B=R
```

## Options

| Flag | Description |
|------|-------------|
| `-o DIR` | Write output files to DIR (directory mode) |
| `-p GLOB` | Filename pattern for directory scanning (default: `*`) |
| `-r` | Recursively scan directories |
| `-n` | Dry run -- print planned operations without writing |
| `-v` | Verbose output with per-file timing |
| `-h` | Display help |
| `--version` | Print version |

## Supported formats

PNG, JPG, BMP, TGA (inferred from the output file extension).

## Performance

Build with `-DCMAKE_BUILD_TYPE=Release` for optimized binaries. Debug builds are significantly slower.

Use `-v` to see per-file timing broken down by load, remap, and write stages. PNG writing is typically the bottleneck due to compression.

## License

MIT. Uses [stb](https://github.com/nothings/stb) libraries (public domain).

# MatMorpher2

This project is an extension of [MatMorpher](https://github.com/AlbanGauthier/Matmorpher)
to support interpolation between more than two materials and provides an improved
roughness interpolation. A technical report is available
[here](https://nmisyats.github.io/files/matmorpher.pdf).

## Dependencies

Install `vcpkg` for dependencies management and install the following libraries:

```bash
vcpkg.exe install glfw3 --triplet x64-windows
```

Python is also required.

## Clone

Clone the entire project with:

```bash
git clone --recursive https://github.com/graphdeco/matmorpher.git
```

## Compile and run

```bash
cd matmorpher
mkdir bin
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

The executable is generated in the `bin` directory. Run it from within this directory
via:
```bash
.\MatMorpher.exe material1 material2 material3 ... --sky path\to\envmap.hdr
```

## Run with custom materials

### Materials format

Each material must be stored as a subdirectory in `bin/materials` and contain the
following textures:
- `color.png`: RGB8 base color;
- `normal.png`: RGB8 normal map;
- `hmr.png`: RGB16 combination of the height, metallicness and roughness maps.

The `hmr.png` file can be generated with the `prepare.py` script (requires Python
with opencv-python) if the material contains a `height.png`, `metallic.png`
and `roughness.png` textures:

```bash
python prepare.py -h
```
```txt
usage: prepare [-h] MATERIAL [MATERIAL ...]

Prepares material folders for MatMorpher

positional arguments:
  MATERIAL    List of materials folder paths

options:
  -h, --help  show this help message and exit
```

MatMorpher has been tested with **4K square textures**. It hasn't been tested on
other image sizes. Up to 4 different materials can currently be interpolated together.

### Warpgrid files

Generate the warpgrids between pairs of materials using the 
[first version of MatMorpher](https://github.com/AlbanGauthier/Matmorpher).
Store the generated `.txt` files at the root of `bin/materials`.

### Running MatMorpher

In the `bin` directory run:

```bash
.\MatMorpher.exe material_A material_B ... --sky ...
```

This will launch MatMorpher with the listed materials, which must be located in the
`bin/materials` directory. For every pair of materials, a warp map file named
`warp_<first>_<second>.txt` must also be present in `bin/materials`, where `<first>`
is the material that appears earlier on the command line.

For example, to run

```bash
.\MatMorpher.exe fish4K lumber4K medieval4K --sky .\envmap.hdr
```

requires that the files
`warp_fish4K_lumber4K.txt`, `warp_fish4K_medieval4K.txt` and
`warp_lumber4K_medieval4K.txt` can be found in `bin/materials`.

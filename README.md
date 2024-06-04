# MatMorpher2

## Dependencies

Install `vcpkg` for dependencies managment and install the following libraries:

```bash
vcpkg.exe install glfw3 --triplet x64-windows
```

## Compile and run

```bash
mkdir bin
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=path/to/vcpkg.cmake
cd ..
.\compile.bat
```

The executable is generated in the `bin` directory.

## Run with custom materials

### Materials format

Each material must be stored as a subdirectory in `bin/materials` and contain the
following textures:
- `color.png`: RGB8 base color;
- `normal.png`: RGB8 normal map;
- `hmr.png`: RGB16 combinations of the height, metallicness and roughness maps;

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

MatMorpher has been tested with **4K square textures**, it hasn't been tested on
other image sizes.

### Warpgrid files

Generate the warpgrids between pairs of material using the 
[first version of MatMorpher](https://github.com/AlbanGauthier/Matmorpher).
Store the generated `.txt` files at the root of `bin/materials`.

### Running MatMorpher

In the `bin` directory run:

```bash
.\MatMorpher.exe material_A material_B ...
```

This will launch MatMorpher with the listed materials, which must be located in the
`bin/materials` directory as well as all pairs' warp map files
in ascending order with the names: `warp_material_A_material_B.txt`.

For example, to run

```bash
.\MatMorpher.exe fish4K lumber4K medieval4K
```

requires that the files
`warp_fish4K_lumber4K.txt`, `warp_fish4K_medieval4K.txt` and
`warp_lumber4K_medieval4K.txt` can be found in `bin/materials`.
# MatMorpher2

## Dependencies

Install `vcpkg` for dependencies managment and install the following libraries:
```
.\vcpkg.exe install eigen3 --triplet x64-windows
.\vcpkg.exe install libpng --triplet x64-windows
.\vcpkg.exe install glfw3 --triplet x64-windows
```

## Compile and run

Make sure the required files are present in a `bin` folder at the root of the project:
- `glfw3.dll`
- folders `fish4K`, `lumber4K` and `medieval4K` of the materials
- warpmap files `warp_fish4K_lumber4K.txt`, `warp_fish4K_medieval4K.txt` and `warp_lumber4K_medieval4K.txt`

Make sure the material folders contain a `hmr.png` texture combining height, metallic and roughness values. You can prepare the material folders by using:

```
python prepare.py materialFolder1 materialFolder2...
```

(Requires Python with opencv-python)

Then compile and run the project, replacing the path with your path the the `vcpkg`
installation directory:

```
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=path/to/vcpkg.cmake
cd ..
.\compile.bat
```

The `compile.bat` script builds the binaries and automatically runs `bin/MatMorpher.exe`

## Run with custom materials

In the `bin` directory run:
```
.\MatMorpher.exe materialFolderA materialFolderB ...
```
This will launch MatMorpher with the listed materials. This requires that `materialFolderA`,
`materialFolderB`... are present in the `bin/materials` directory as well as all pairs' warp map files
in ascending order with the names: `warp_materialFolderA_materialFolderB.txt`, i.e. if materials
`A`, `B` and `C` are passed to MatMorpher, it will look for the files: `warp_A_B.txt`, `warp_A_C.txt`
and `warp_B_C.txt`.

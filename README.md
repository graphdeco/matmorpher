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
- folders `fish4K` and `lumber4K` of the materials
- warpmap file `warp_fish4K_lumber4K.txt`

Then run:

```
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=path/to/vcpkg.cmake
cd ..
.\compile.bat
```

The `compile.bat` script builds the binaries and automatically runs `bin/MatMorpher.exe`
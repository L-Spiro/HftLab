# HOW TO BUILD

## Generate a Microsoft® Visual Studio® Project

### Build Instructions

Open a Microsoft® Visual Studio® Developer Command Prompt (`Microsoft® Visual Studio®` -> `Tools` -> `Command Line` -> `Developer Command Prompt`)

Go to the project:

```cmd
cd "<path to project>"

```

Example:

```cmd
cd "C:\My Projects\HftLab"

```

Remove previous build directories if any:

```cmd
rmdir /s /q build64
rmdir /s /q build32

```

To generate a 64-bit project:

```cmd
cmake -B build64 -G "Visual Studio 17 2022" -A x64

```

To generate a 32-bit project:

```cmd
cmake -B build32 -G "Visual Studio 17 2022" -A Win32

```

`"Visual Studio 18 2026"` is another option, or you may select a different version of Microsoft® Visual Studio®.

The `build64` or `build32` directories will contain the generated solution (`HftLab.sln`).
Once loaded, right-click the `SpscRingBufferTest` project in the Solution Explorer and select `Set as Startup Project`.



# HOW TO BUILD (macOS & Linux)

## Generate and Build via Command Line

### Build Instructions

Open your preferred Terminal application.

Go to the project:

```bash
cd "<path to project>"

```

Example:

```bash
cd "~/Projects/HftLab"

```

Remove previous build directories if any:

```bash
rm -rf build

```

To generate the project build files (this defaults to Unix Makefiles, though you can append `-G Ninja` if you prefer the Ninja build system):

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release

```

To compile the project, utilizing all available CPU cores:

```bash
cmake --build build --config Release -j

```

Once compilation is complete, the executable will be located in the `build/bin` directory.
To run the generated benchmark:

```bash
./build/bin/SpscRingBufferTest

```

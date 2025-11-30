# Oriental Autotune Plugin

A real-time monophonic "Oriental Autotune" audio plugin built with JUCE. Features microtonal detection, selectable Maqam scales, and a modern tuner UI.

## Features
- **Real-time Pitch Detection**: Uses YIN algorithm for accurate monophonic pitch tracking.
- **Microtonal Scales**: Support for 24-TET and custom Oriental scales (Maqam Rast, Bayati, Hijaz, etc.).
- **Pitch Correction**: Snaps detected pitch to the nearest microtonal scale degree.
- **Visual Feedback**: Tuner display showing input pitch, target pitch, and deviation in cents.
- **Controls**:
    - **Scale**: Select from predefined Maqams.
    - **Root**: Set the root note of the scale.
    - **Amount**: Control the strength of the pitch correction.
    - **Speed**: Control how fast the correction applies (Robotic vs Natural).

## Build Instructions

### Prerequisites
- **CMake** (3.15 or higher)
- **C++ Compiler** (Clang/LLVM, GCC, or MSVC) supporting C++17
- **Git**

### Building with CMake

1.  Clone the repository:
    ```bash
    git clone <repository-url>
    cd OrientalAutotune
    ```

2.  Configure the project (this will download JUCE automatically):
    ```bash
    cmake . -B build
    ```

3.  Build the plugin:
    ```bash
    cmake --build build --config Release
    ```

### Output
The compiled plugin (VST3/AU) will be located in the `build/OrientalAutotune_artefacts/Release` directory.

## Installation (How to use in a DAW)

### macOS
1.  **VST3**: Copy `OrientalAutotune.vst3` to `/Library/Audio/Plug-Ins/VST3/`.
2.  **AU**: Copy `OrientalAutotune.component` to `/Library/Audio/Plug-Ins/Components/`.
3.  Restart your DAW (Logic Pro, Ableton, Reaper, etc.) and scan for new plugins.

### Windows
1.  **VST3**: Copy `OrientalAutotune.vst3` to `C:\Program Files\Common Files\VST3\`.
2.  Restart your DAW and scan for new plugins.

### Building on Windows
1.  Install **Visual Studio 2022** (Community Edition is free) with "Desktop development with C++".
2.  Open a command prompt (or PowerShell).
3.  Run:
    ```cmd
    cmake . -B build
    cmake --build build --config Release
    ```
4.  Alternatively, you can open the folder in Visual Studio directly (File > Open > CMake).
2.  Select a **Scale** (e.g., Maqam Rast) and **Root Note**.
3.  Adjust **Amount** to 100% for hard tuning or lower for subtle correction.
4.  Sing or play into the microphone!

## Adding Custom Scales
Currently, scales are hardcoded in `Source/DSP/ScaleManager.cpp`. To add more:
1.  Open `Source/DSP/ScaleManager.cpp`.
2.  Add a new `Scale` entry in `addPredefinedScales()`.
3.  Recompile.

## License
MIT
# autotune_Oriental
# autotune_Oriental

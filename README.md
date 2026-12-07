🌐 **Language:** English | [Русский](README.ru.md)

# TelemetryLogViewer

A lightweight, high-performance desktop telemetry and log viewer built with **C++17**, **Dear ImGui**, and **ImPlot**.

Designed for instant loading, real-time visualization, and anomaly diagnostics of large telemetry datasets using GPU-accelerated rendering (OpenGL) — packed into a single standalone executable with zero external dependencies.
[![Download Latest Release](https://img.shields.io/github/v/release/alex-p-89/TelemetryLogViewer?style=for-the-badge&logo=windows&label=Download%20Windows%20x64)](https://github.com/alex-p-89/TelemetryLogViewer/releases/latest)

![Application Demo](samples/demo.gif)

## Key Features

* **High Performance:** Smooth real-time rendering of hundreds of thousands of data points powered by OpenGL 3 and ImPlot.
* **Interactive Data Exploration:** Fast zooming, panning, axis synchronization, and cursor value inspection.
* **Error Detection & CSV Export:** Automated detection of physical layer errors (checksum mismatches) and logical anomalies (status flags), with one-click export of corrupted/flagged records to `.csv` for further debugging.
* **Built-in Signal Generator:** Synthetic telemetry generator for rapid testing and validation without hardware logs.
* **Zero-Dependency & Portable:** Compiles into a single standalone `.exe` (several MB) with no runtime installers or external DLLs required.

## Log Format & Error Diagnostics

The parser processes structured telemetry frames (e.g., binary or delimited logs) containing timestamps, channel values, status bitmasks, and packet checksums.

* **Visual Error Highlighting:** Detected anomalies are highlighted directly on the plots with color-coded markers and vertical indicators, allowing instant visual correlation between signal spikes and communication/logic faults.
* **Two-Level Validation:**
  1. **Physical Layer (Checksum):** Detects corrupted frames, transmission drops, and bit flips via CRC/checksum verification.
  2. **Logical Layer (Status Flags):** Parses hardware/firmware status registers to flag out-of-range states, sensor faults, or protocol warnings.
* **Diagnostic CSV Export:** Generates a clean, filtered `.csv` report containing only timestamps, channel values, and error codes for faulty frames — ready for sharing with hardware/firmware teams or opening in Excel/Python.

## Tech Stack

* **Language:** C++17
* **GUI & Plotting:** Dear ImGui, ImPlot
* **Graphics & Platform:** Win32 API, OpenGL
* **Build System:** CMake, MinGW / MSVC

## Building from Source

All required dependencies (`imgui`, `implot`) are vendored inside the `external/` directory — no package managers or external SDK setup needed.

### Windows (CMake + MinGW / MSVC)
```bash
git clone https://github.com/alex-p-89/TelemetryLogViewer.git
cd TelemetryLogViewer

cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
The standalone executable will be generated inside the `build/` directory.

## Project Structure

```text
├── src/            # Application source code (log parser, UI, plotting, CSV exporter)
├── external/       # Vendored dependencies (Dear ImGui, ImPlot)
└── CMakeLists.txt  # CMake build configuration
```

## Custom Development & Contact

Available for freelance work and custom engineering software development (custom telemetry protocols, real-time Serial/COM/UDP streaming, specialized data visualization).

* **Email:** [alex.p.89.dev@gmail.com](mailto:alex.p.89.dev@gmail.com)


## PIF Codec C++

This is a high-performance C++ implementation of the PIF (Petite Image Format) image codec. The project supports both fully lossless (`archive`) and lossy (`photo_*`) compression profiles.

## Features

*   **Multi-Profile Compression:**
    *   `archive`: 100% lossless compression using Reversible Color Transform (RCT).
    *   `photo_high`: High-quality lossy compression for photographs.
    *   `photo_compact`: Compact lossy compression for photographs.
*   **High Performance:** Written in C++ and utilizes multithreading to significantly accelerate the encoding process.
*   **Cross-Platform:** Uses CMake for easy compilation across Linux, macOS, and Windows.

## Prerequisites

To build the project, you need the following installed on your system:
*   A C++17 compliant compiler (e.g., g++ or Clang)
*   CMake (version 3.10+)
*   Zstandard library (development version)

On Debian/Ubuntu-based systems, you can install these prerequisites with:
```bash
sudo apt-get update && sudo apt-get install build-essential cmake libzstd-dev
```

## Build Instructions

1.  **Clone the repository:**
    ```bash
    git clone https://github.com/YOUR_USERNAME/YOUR_REPOSITORY.git
    cd YOUR_REPOSITORY
    ```

2.  **Create a `build` directory and configure the project with CMake:**
    ```bash
    mkdir build
    cd build
    cmake ..
    ```

3.  **Compile the code:**
    ```bash
    make
    ```
    After a successful build, an executable named `pif_app` will be created in the `build` directory.

## Usage

**Important:** The application should be run from the **root directory** of the project so it can correctly access file paths (like `assets/`).

### Encoding an Image (e.g., PNG -> PIF)

**Format:**
```bash
./build/pif_app encode [input_path] [output_path.pif] [profile]
```
*   `[input_path]`: Path to the source image (e.g., `assets/test.png`).
*   `[output_path.pif]`: Where to save the resulting `.pif` file (e.g., `output/test.pif`).
*   `[profile]`: The compression profile to use (`archive`, `photo_high`, or `photo_compact`).

**Example:**
```bash
./build/pif_app encode assets/test.png assets/encoded_test.pif photo_high
```

### Decoding an Image (PIF -> PNG)

**Format:**
```bash
./build/pif_app decode [input_path.pif] [output_path.png]
```
*   `[input_path.pif]`: Path to the `.pif` file to decode (e.g., `output/test.pif`).
*   `[output_path.png]`: Where to save the restored PNG image (e.g., `assets/restored.png`).

**Example:**
```bash
./build/pif_app decode assets/encoded_test.pif assets/restored_from_pif.png
```
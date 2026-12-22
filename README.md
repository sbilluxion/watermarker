# Documentation of the project

> [!NOTE]
> Made by: Sergey Balberin, Pavel Garifulin, M3101 \
> Checked by: Vladislav Povyshev

- Project name: Watermarker
- Purpose of the project: creating a console app that adds watermark to a BMP image 

## Table of contents

1. [Used technologies and goals of the project](#used-technologies-and-goals-of-the-project)
2. [Getting started](#getting-started)
3. [Watermarking algorithm](#watermarking-algorithm)
4. [Our team](#our-team)
5. [Results](#results)
6. [Future features](#future-features)

## Used technologies and goals of the project
### Technologies
| Technology | Purpose |
|------------|:--------|
| C++23     | Main language |
| STL        | Working with algs, containers and strings |
| fstream     | Reading and writing binary files          |
| filesystem | Working with filesystem                   |
| CMake      | Automation of building the project    |
| GoogleTest(GTest) | Unit and integration testing      |
| CTest      | Automated test launch                     |
| Git        | Version control                           |
| GitHub     | Cooperative work, work with branches and pull requests |
| GitHub actions | CI/CD |
### Goals
- Team work by using Git and GitHub
- Working with branches, merging and pull requests
- Using principles of the object oriented programming
- Working with binary files and inside structure of the BMP format
- Implementation of the image editing algorithms without side libraries
- Organization of the project building by using Cmake
- Writing automated tests by using GoogleTest
- Setting up CI/CD by using GitHub Actions
- Writing technical documentation in .md format

## Getting started 

### Requirements

- A compiler with C++23 support (GCC, Clang or MSVC).
- CMake 3.20 or higher.
- Git.
- An internet connection to download GoogleTest if it is not installed locally.

### Installation

Clone the repository and navigate to the project directory:

```bash
git clone https://github.com/sbilluxion/watermarker
cd watermarker
```

### Building the Project

Configure the project using CMake:

```bash
cmake -S . -B build
```

Build the project:

```bash
cmake --build build
```

### Usage

> [!TIP]
> You can try our app by using prepared BMP files located in [bmp_examples](/bmp_examples/)

Pass three file paths and optionally specify the watermark opacity.

```bash
./build/watermark <input.bmp> <watermark.bmp> <output.bmp> [alpha]
```

| Argument | Description |
|----------|-------------|
| `input.bmp` | Path to the original BMP image |
| `watermark.bmp` | Path to the watermark BMP image |
| `output.bmp` | Path to the resulting BMP image |
| `alpha` | Optional fraction (`0.3`–`0.5`) or percentage (`30`–`50`) without the `%` sign. Both ranges include their endpoints. Default is `0.5` (50%). |

These commands produce identical images at 40% opacity.

```bash
./build/watermark original.bmp logo.bmp result.bmp 0.4
./build/watermark original.bmp logo.bmp result-percent.bmp 40
```

Decimal percentages are also valid. For example, `42.5` and `0.425` both set the opacity to 42.5%.

### Image Requirements

- Both images must be uncompressed 24-bit BMP files.
- The watermark dimensions must not exceed the original image dimensions.
- The output file must be different from both input files.

### Running Tests

Run all automated tests using CTest:

```bash
ctest --test-dir build --output-on-failure
```

> [!IMPORTANT]
> The tests cover BMP reading and writing, pixel manipulation,
> watermark blending, input validation and error handling.

## Watermarking algorithm


The program applies a watermark using an alpha blending algorithm
with an opacity of 30% to 50%. Fractional channel values are rounded down.

### How It Works

1. Load both the original image and the watermark into memory.
2. Validate the dimensions of both images.
3. Calculate the position of the watermark in the bottom-right corner
   of the original image.
4. Iterate through each pixel of the watermark.
5. Blend the corresponding color channels of both images.
6. Save the resulting image as a new BMP file.

### Pixel Blending

Each color channel (Red, Green and Blue) is calculated independently
using the following formula:

$$
C_{result} = C_{original} \cdot (1 - \alpha) + C_{watermark} \cdot \alpha
$$

At the default opacity of 50%, the formula simplifies to:

$$
C_{result} = \frac{C_{original} + C_{watermark}}{2}
$$

The resulting RGB values are calculated as follows:

- `R = (R_original + R_watermark) / 2`
- `G = (G_original + G_watermark) / 2`
- `B = (B_original + B_watermark) / 2`

### Example

| Color Channel | Original | Watermark | Result |
|---------------|----------|-----------|--------|
| Red           | 200      | 100       | 150    |
| Green         | 150      | 50        | 100    |
| Blue          | 100      | 200       | 150    |

This approach preserves the visibility of the original image while
making the watermark clearly visible. Pixels outside the watermark
area remain unchanged.

## Our team

- Balberin Sergey: Implementation of the watermark overprinting, documentation, integration

- Garifulin Pavel: Implementation of the class to work with BMP, CI/CD, integration

## Results

The following example demonstrates the watermarking algorithm
with 50% opacity.

| Original Image | Watermark | Result |
|:--------------:|:---------:|:------:|
| ![Original](photos/original.jpeg) | ![Watermark](photos/watermark.jpg) | ![Result](photos/result.jpg) |

## Future features

The following improvements could be implemented in future versions
of the project:

- **Additional image formats** — support for PNG, JPEG and other image formats.
- **Custom watermark positioning** — support placement in different corners, the center or at user-defined coordinates.
- **Automatic resizing** — scale the watermark to fit the original image while preserving its aspect ratio.
- **Transparency support** — support 32-bit images with an alpha channel.
- **Batch processing** — apply a watermark to multiple images simultaneously.
- **Text watermarks** — generate watermarks from user-defined text.
- **Graphical user interface (GUI)** — provide an interactive interface with a real-time preview.
- **Multithreading** — improve performance when processing large images.
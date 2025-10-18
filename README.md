# Image Editor

Command-line **C** program that implements a simplified image editor for **PGM** (grayscale) and **PPM** (color) images.  
It supports loading, saving, cropping, selecting regions, applying filters, computing histograms, and equalizing brightness.

---

## Overview
The program processes and transforms images in NetPBM formats (P2, P3, P5, P6), offering both ASCII and binary modes.  
It allows pixel-level operations through commands entered in the terminal, managing dynamic memory for each image.

**Language:** C  
**Focus:** Image processing, file parsing, filters, histograms, dynamic memory management  

---

## Features

### Image Management
- **`LOAD <file>`** — loads a new PGM or PPM image  
- **`SAVE <file> [ascii]`** — saves the current image in binary or ASCII format  
- **`EXIT`** — frees all allocated memory and closes the program  

### Selection and Cropping
- **`SELECT <x1> <y1> <x2> <y2>`** — selects a rectangular region for editing  
- **`SELECT ALL`** — selects the entire image  
- **`CROP`** — crops the image to the current selection  

### Image Transformations
- **`APPLY EDGE`**, **`APPLY SHARPEN`**, **`APPLY BLUR`**, **`APPLY GAUSSIAN_BLUR`** — apply convolution filters to color images  
- **`EQUALIZE`** — performs histogram equalization on grayscale images  
- **`HISTOGRAM <max_stars> <bins>`** — displays the brightness distribution of a grayscale image  
- **`ROTATE <angle>`** — rotates the selection by multiples of 90° (only for square regions)  

---

## Example Commands
```
LOAD sample.ppm
SELECT ALL
APPLY SHARPEN
CROP
SAVE result.ppm
EXIT
```

---
## Learning Outcomes
- Implemented NetPBM image parsing and binary I/O  
- Applied convolution filters and histogram equalization algorithms  
- Practiced memory-safe dynamic allocation for image matrices  
- Designed a modular, command-based image editing system in C 
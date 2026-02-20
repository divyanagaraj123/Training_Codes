# Training Repository

This repository contains training programs written in C for understanding
camera capture using V4L2 and basic image format conversions.

- BMP file creation
- Single and multi-frame capture using V4L2
- Image format conversion between BMP and YUYV (YUV422)

## Contents

### 1.create_bmp
C program to create a BMP image file.
**Purpose:**
- Understand BMP file format
- Learn header creation and pixel storage

**Output:**
- .bmp image file

### 2.v4l2_single_frame
Captures a **single frame** from a V4L2 camera device.

**Concepts covered:**
- V4L2 device open and configuration
- ioctl calls
- Buffer handling
- Single frame capture

**Output:**
- Raw frame (YUYV format)

### 3.v4l2_multiframe
Captures **multiple frames** from a V4L2 camera using streaming.

**Concepts covered:**
- MMAP buffer allocation
- Start/stop streaming
- Frame dequeue and enqueue
- Continuous frame capture

**Output:**
- Multiple raw YUYV frame files

### 4.bmp_to_yuv
Converts a BMP image into **YUYV (YUV422)** format.

**Concepts covered:**
- RGB to YUV color space conversion
- YUYV pixel packing
- Image format understanding

**Input:**
- .bmp file

**Output:**
- .yuyv raw file

## Build Instructions

Use GCC to compile the programs:

gcc create_bmp.c -o create_bmp
gcc v4l2_single_frame.c -o v4l2_single_frame
gcc v4l2_multiframe.c -o v4l2_multiframe
gcc bmp_to_yuv.c -o bmp_to_yuv


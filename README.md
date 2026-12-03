Mini CT Viewer

A desktop-based CT image viewer developed using C++ and Qt Widgets.

Features
- Open a folder containing CT images.
- Navigate between image slices.
- Zoom in and navigate the image.
- Adjust brightness and contrast.
- Line measurement in pixels.
- Rectangle annotation with pixel dimensions.

Technologies Used
- C++
- Qt Widgets
- Qt 6.12.1
- CMake

Development Environment
- Operating System: Windows 64-bit
- Compiler: MinGW 64-bit
- Qt Version: 6.12.1

Build Steps
1. Open Qt Creator.
2. Open the project using `CMakeLists.txt`.
3. Select the Qt 6.12.1 MinGW 64-bit kit.
4. Configure the project.
5. Build the project.
6. Run the application.

Supported Image Formats
PNG, JPG, JPEG and BMP.

Note
This version loads standard image files. Actual DICOM support is not implemented.
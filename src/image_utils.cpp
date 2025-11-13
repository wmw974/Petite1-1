// src/image_utils.cpp
#include "../include/image_utils.hpp"
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../include/stb_image_write.h"

Image loadImage(const std::string& filepath) {
    Image img;
    int width, height, channels;
    unsigned char* data = stbi_load(filepath.c_str(), &width, &height, &channels, 0);
    if (data == nullptr) {
        std::cerr << "ERROR: Could not load image: " << filepath << " (" << stbi_failure_reason() << ")" << std::endl;
        img.width = 0;
    } else {
        std::cout << "LOG: Loaded " << filepath << " (" << width << "x" << height << ", " << channels << " channels)." << std::endl;
        img.width = width;
        img.height = height;
        img.channels = channels;
        img.data.assign(data, data + (width * height * channels));
        stbi_image_free(data);
    }
    return img;
}

bool saveImage(const Image& image, const std::string& filepath) {
    if (image.data.empty()) {
        std::cerr << "ERROR: Cannot save an empty image." << std::endl;
        return false;
    }
    int success = stbi_write_png(filepath.c_str(), image.width, image.height, image.channels, image.data.data(), image.width * image.channels);
    if (success) {
        std::cout << "LOG: Image saved to " << filepath << std::endl;
    } else {
        std::cerr << "ERROR: Could not save image to " << filepath << std::endl;
    }
    return success != 0;
}
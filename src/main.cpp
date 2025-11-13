// src/main.cpp (Universal Converter Version)
#include <iostream>
#include <string>
#include <vector>
#include <stdexcept>
#include <map> // Required for PIFProfile map
#include "../include/pif_codec.hpp"
#include "../include/image_utils.hpp"

void print_usage() {
    std::cerr << "Usage:\n"
              << "  To Encode: pif_app encode <input_path> <output.pif> <profile>\n"
              << "  To Decode: pif_app decode <input.pif> <output_path.png>\n"
              << "Available profiles: archive, photo_high, photo_compact\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string mode = argv[1];
    PIFCodec my_codec;

    try {
        if (mode == "encode" && argc == 5) {
            std::string input_path = argv[2];
            std::string output_path = argv[3];
            std::string profile = argv[4];
            
            std::cout << "--- Encoding Image ---\n";
            std::cout << "Input: " << input_path << "\n";
            std::cout << "Output: " << output_path << "\n";
            std::cout << "Profile: " << profile << "\n\n";

            Image source_image = loadImage(input_path);
            if (source_image.width == 0) {
                return 1;
            }

            // For lossy profiles, we need a 3-channel BGR image.
            // For lossless, we can use the original channel count (e.g., 4 for BGRA).
            if (profile != "archive" && source_image.channels == 4) {
                 Image source_bgr = {source_image.width, source_image.height, 3};
                 source_bgr.data.reserve((size_t)source_bgr.width * source_bgr.height * 3);
                 for(size_t i = 0; i < (size_t)source_image.width * source_image.height; ++i) {
                     source_bgr.data.push_back(source_image.data[i*4+0]);
                     source_bgr.data.push_back(source_image.data[i*4+1]);
                     source_bgr.data.push_back(source_image.data[i*4+2]);
                 }
                 my_codec.encode(source_bgr, output_path, profile);
            } else {
                 my_codec.encode(source_image, output_path, profile);
            }

            std::cout << "\nEncoding finished successfully.\n";

        } else if (mode == "decode" && argc == 4) {
            std::string input_path = argv[2];
            std::string output_path = argv[3];
            
            std::cout << "--- Decoding Image ---\n";
            std::cout << "Input: " << input_path << "\n";
            std::cout << "Output: " << output_path << "\n\n";

            Image decoded_image = my_codec.decode(input_path);
            if (decoded_image.width == 0) {
                std::cerr << "Error during decoding process.\n";
                return 1;
            }

            if (!saveImage(output_path, decoded_image)) {
                std::cerr << "Error saving decoded image to " << output_path << "\n";
                return 1;
            }
            std::cout << "\nDecoding and saving finished successfully.\n";

        } else {
            print_usage();
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "An unexpected error occurred: " << e.what() << '\n';
        return 1;
    }

    return 0;

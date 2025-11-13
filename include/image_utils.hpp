// include/image_utils.hpp

#ifndef IMAGE_UTILS_HPP
#define IMAGE_UTILS_HPP

#include "pif_codec.hpp" // Image სტრუქტურისთვის
#include <string>

// ფუნქცია, რომელიც სურათს ფაილიდან ჩატვირთავს
Image loadImage(const std::string& filepath);

// ფუნქცია, რომელიც Image სტრუქტურას PNG ფაილად შეინახავს
bool saveImage(const Image& image, const std::string& filepath);

#endif // IMAGE_UTILS_HPP
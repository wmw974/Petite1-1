// include/pif_codec.hpp (Preparing for Multithreading)
#ifndef PIF_CODEC_HPP
#define PIF_CODEC_HPP

#include <vector>
#include <string>
#include <cstdint>
#include <map>

struct Image {
    int width = 0; int height = 0; int channels = 0;
    std::vector<unsigned char> data;
};

struct PIFProfile {
    bool lossless;
    int y_bits;
    int c_bits;
};

class PIFCodec {
public:
    PIFCodec();
    ~PIFCodec();
    void encode(const Image& input, const std::string& output_path, const std::string& profile_name);
    Image decode(const std::string& input_path);

private:
    std::vector<uint8_t> filter_core(const Image& image);
    // NEW: Worker function for multithreading. Processes a horizontal slice of the image.
    void filter_core_chunk(const Image& image, int start_row, int end_row, std::vector<uint8_t>& output);

    Image decode_core(const std::vector<uint8_t>& filtered_data, int w, int h, int c);
    std::vector<uint8_t> encode_chroma(const std::vector<uint8_t>& channel_data, int w, int h);
    std::vector<uint8_t> decode_chroma(const std::vector<uint8_t>& filtered_data, int w, int h);
    void quantize(std::vector<uint8_t>& channel_data, int bits);
    
    // Original floating-point conversions (kept for reference/testing if needed)
    Image convert_bgr_to_ycrcb(const Image& bgr_image);
    Image convert_ycrcb_to_bgr(const Image& ycrcb_image);
    
    // Fixed-point conversion functions
    Image convert_bgr_to_ycrcb_fixed(const Image& bgr_image);
    Image convert_ycrcb_to_bgr_fixed(const Image& ycrcb_image);
    
    // Lossless optimizations
    void apply_rct(Image& image);
    void reverse_rct(Image& image);

    // Predictors
    static inline uint8_t paeth_predictor(uint8_t a, uint8_t b, uint8_t c);
    static inline uint8_t median_clamp_predictor(uint8_t l, uint8_t u, uint8_t ul);
    static inline uint8_t weighted_average_predictor(uint8_t l, uint8_t u, uint8_t ul);
    
    static const std::map<std::string, PIFProfile> PROFILES;
};

#endif
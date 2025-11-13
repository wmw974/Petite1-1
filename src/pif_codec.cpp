// src/pif_codec.cpp (Multithreading - Final & Fixed)
#include "../include/pif_codec.hpp"
#include "../include/pif_header.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <zstd.h>
#include <functional>
#include <algorithm>
#include <numeric>
#include <iterator>
#include <cstring>
#include <thread>
#include <chrono>
#include <iomanip> // <-- FIXED: Added the missing header

#if defined(__linux__) || defined(__APPLE__)
#include <endian.h>
#endif

const std::map<std::string, PIFProfile> PIFCodec::PROFILES = {
    {"archive", {true, 8, 8}}, {"photo_high", {false, 7, 6}}, {"photo_compact", {false, 6, 5}}
};
uint8_t PIFCodec::paeth_predictor(uint8_t a, uint8_t b, uint8_t c) { int p=a+b-c;int pa=std::abs(p-a),pb=std::abs(p-b),pc=std::abs(p-c);if(pa<=pb&&pa<=pc)return a;if(pb<=pc)return b;return c;}
uint8_t PIFCodec::median_clamp_predictor(uint8_t l, uint8_t u, uint8_t ul) { int p=(int)l+u-ul;uint8_t min_lu=std::min(l,u),max_lu=std::max(l,u);if(p<min_lu)return min_lu;if(p>max_lu)return max_lu;return(uint8_t)p;}
uint8_t PIFCodec::weighted_average_predictor(uint8_t l, uint8_t u, uint8_t) { return((int)l*2+u)/3;}

void PIFCodec::quantize(std::vector<uint8_t>& d, int b) { if(b>=8)return; uint8_t m=0xFF<<(8-b); for(auto& p:d){p&=m;}}
Image PIFCodec::convert_bgr_to_ycrcb(const Image& bgr_img) {
    Image ycrcb_img={bgr_img.width,bgr_img.height,3}; size_t ps=(size_t)bgr_img.width*bgr_img.height;
    std::vector<uint8_t> y(ps),cr(ps),cb(ps); int ch=bgr_img.channels;
    for(size_t i=0;i<ps;++i){double b=bgr_img.data[i*ch+0],g=bgr_img.data[i*ch+1],r=bgr_img.data[i*ch+2];
    y[i]=std::max(0.0,std::min(255.0,0.299*r+0.587*g+0.114*b));
    cr[i]=std::max(0.0,std::min(255.0,0.5*r-0.4187*g-0.0813*b+128));
    cb[i]=std::max(0.0,std::min(255.0,-0.1687*r-0.3313*g+0.5*b+128));}
    ycrcb_img.data.insert(ycrcb_img.data.end(),y.begin(),y.end());
    ycrcb_img.data.insert(ycrcb_img.data.end(),cr.begin(),cr.end());
    ycrcb_img.data.insert(ycrcb_img.data.end(),cb.begin(),cb.end());
    return ycrcb_img;
}
Image PIFCodec::convert_ycrcb_to_bgr(const Image& ycrcb_img) {
    Image bgr_img={ycrcb_img.width,ycrcb_img.height,4}; size_t ps=(size_t)ycrcb_img.width*ycrcb_img.height; bgr_img.data.resize(ps*4);
    const uint8_t* y_p=ycrcb_img.data.data(), *cr_p=y_p+ps, *cb_p=cr_p+ps;
    for(size_t i=0;i<ps;++i){double y=y_p[i],cr=cr_p[i],cb=cb_p[i];
    double r=y+1.402*(cr-128),g=y-0.344136*(cb-128)-0.714136*(cr-128),b=y+1.772*(cb-128);
    bgr_img.data[i*4+0]=std::max(0.0,std::min(255.0,b));
    bgr_img.data[i*4+1]=std::max(0.0,std::min(255.0,g));
    bgr_img.data[i*4+2]=std::max(0.0,std::min(255.0,r));
    bgr_img.data[i*4+3]=255;}
    return bgr_img;
}
Image PIFCodec::convert_bgr_to_ycrcb_fixed(const Image& bgr_img) {
    Image ycrcb_img={bgr_img.width,bgr_img.height,3}; const size_t ps=(size_t)bgr_img.width*bgr_img.height; ycrcb_img.data.resize(ps*3);
    uint8_t* y_p=ycrcb_img.data.data(); uint8_t* cr_p=y_p+ps; uint8_t* cb_p=cr_p+ps; const int ch=bgr_img.channels;
    for(size_t i=0;i<ps;++i){const int b=bgr_img.data[i*ch+0],g=bgr_img.data[i*ch+1],r=bgr_img.data[i*ch+2];
    int y_val=((77*r+150*g+29*b+128)>>8),cb_val=((-43*r-85*g+128*b+128)>>8)+128,cr_val=((128*r-107*g-21*b+128)>>8)+128;
    y_p[i]=std::max(0,std::min(255,y_val));cb_p[i]=std::max(0,std::min(255,cb_val));cr_p[i]=std::max(0,std::min(255,cr_val));}
    return ycrcb_img;
}
Image PIFCodec::convert_ycrcb_to_bgr_fixed(const Image& ycrcb_image) {
    Image bgr_img={ycrcb_image.width,ycrcb_image.height,4}; const size_t ps=(size_t)ycrcb_image.width*ycrcb_image.height; bgr_img.data.resize(ps*4);
    const uint8_t* y_p=ycrcb_image.data.data(); const uint8_t* cr_p=y_p+ps; const uint8_t* cb_p=cr_p+ps;
    for(size_t i=0;i<ps;++i){const int y=y_p[i],cb=cb_p[i],cr=cr_p[i]; const int cr_m=cr-128; const int cb_m=cb-128;
    int r_val=y+((359*cr_m+128)>>8),g_val=y-((88*cb_m+183*cr_m+128)>>8),b_val=y+((454*cb_m+128)>>8);
    bgr_img.data[i*4+0]=std::max(0,std::min(255,b_val));bgr_img.data[i*4+1]=std::max(0,std::min(255,g_val));
    bgr_img.data[i*4+2]=std::max(0,std::min(255,r_val));bgr_img.data[i*4+3]=255;}
    return bgr_img;
}

void PIFCodec::apply_rct(Image& image) {
    // FIXED: Corrected indentation for clarity
    if (image.channels < 3) {
        return;
    }
    const size_t num_pixels = (size_t)image.width * image.height;
    const int c = image.channels;
    for (size_t i = 0; i < num_pixels; ++i) {
        uint8_t b = image.data[i*c+0], g = image.data[i*c+1], r = image.data[i*c+2];
        int u = b - g, v = r - g, y = g + ((u + v) >> 2);
        image.data[i*c+0] = static_cast<uint8_t>(y);
        image.data[i*c+1] = static_cast<uint8_t>(u);
        image.data[i*c+2] = static_cast<uint8_t>(v);
    }
}

void PIFCodec::reverse_rct(Image& image) {
    // FIXED: Corrected indentation for clarity
    if (image.channels < 3) {
        return;
    }
    const size_t num_pixels = (size_t)image.width * image.height;
    const int c = image.channels;
    for (size_t i = 0; i < num_pixels; ++i) {
        uint8_t y = image.data[i*c+0];
        int8_t u = static_cast<int8_t>(image.data[i*c+1]);
        int8_t v = static_cast<int8_t>(image.data[i*c+2]);
        int g = y - ((u + v) >> 2), b = u + g, r = v + g;
        image.data[i*c+0] = static_cast<uint8_t>(b);
        image.data[i*c+1] = static_cast<uint8_t>(g);
        image.data[i*c+2] = static_cast<uint8_t>(r);
    }
}

std::vector<uint8_t> PIFCodec::filter_core(const Image& image) {
    int w=image.width,h=image.height,c=image.channels; std::vector<uint8_t> filtered_data((size_t)w*h*(c+1));
    const uint8_t* p=image.data.data(); uint8_t* f=filtered_data.data(); size_t f_idx=0;
    using PredictorFunc=std::function<uint8_t(uint8_t,uint8_t,uint8_t)>;
    PredictorFunc predictors[]={{[](uint8_t,uint8_t,uint8_t){return 0;}},{[](uint8_t l,uint8_t,uint8_t){return l;}},{[](uint8_t,uint8_t u,uint8_t){return u;}},
    {[](uint8_t,uint8_t u,uint8_t ul){return(u+ul)/2;}},{[](uint8_t l,uint8_t,uint8_t ul){return(l+ul)/2;}},{[](uint8_t l,uint8_t u,uint8_t){return(l+u)/2;}},
    paeth_predictor,median_clamp_predictor,weighted_average_predictor};
    for(int y=0;y<h;++y){for(int x=0;x<w;++x){uint8_t best_filter_idx=0; int min_sum_abs_diff=1e9;
    for(uint8_t filter_idx=0;filter_idx<9;++filter_idx){int current_sum_abs_diff=0; for(int k=0;k<c;++k){
    size_t idx=(size_t)y*w*c+(size_t)x*c+k; uint8_t l=(x==0)?0:p[idx-c]; uint8_t u=(y==0)?0:p[idx-(size_t)w*c];
    uint8_t ul=(x==0||y==0)?0:p[idx-(size_t)w*c-c]; uint8_t pred=predictors[filter_idx](l,u,ul); current_sum_abs_diff+=std::abs((int)p[idx]-(int)pred);}
    if(current_sum_abs_diff<min_sum_abs_diff){min_sum_abs_diff=current_sum_abs_diff; best_filter_idx=filter_idx;}}
    f[f_idx++]=best_filter_idx; for(int k=0;k<c;++k){size_t idx=(size_t)y*w*c+(size_t)x*c+k;
    uint8_t l=(x==0)?0:p[idx-c]; uint8_t u=(y==0)?0:p[idx-(size_t)w*c]; uint8_t ul=(x==0||y==0)?0:p[idx-(size_t)w*c-c];
    f[f_idx++]=p[idx]-predictors[best_filter_idx](l,u,ul);}}}
    filtered_data.resize(f_idx); return filtered_data;
}
void PIFCodec::filter_core_chunk(const Image& image, int start_row, int end_row, std::vector<uint8_t>& output) {
    int w = image.width, c = image.channels;
    const uint8_t* p = image.data.data();
    size_t output_offset = (size_t)start_row * w * (c + 1);
    uint8_t* f = output.data() + output_offset;
    size_t f_idx = 0;

    using PredictorFunc = std::function<uint8_t(uint8_t, uint8_t, uint8_t)>;
    PredictorFunc predictors[] = {
        [](uint8_t,uint8_t,uint8_t){return 0;}, [](uint8_t l,uint8_t,uint8_t){return l;},
        [](uint8_t,uint8_t u,uint8_t){return u;}, [](uint8_t,uint8_t u,uint8_t ul){return(u+ul)/2;},
        [](uint8_t l,uint8_t,uint8_t ul){return(l+ul)/2;}, [](uint8_t l,uint8_t u,uint8_t){return(l+u)/2;},
        paeth_predictor, median_clamp_predictor, weighted_average_predictor
    };

    for (int y = start_row; y < end_row; ++y) {
        for (int x = 0; x < w; ++x) {
            uint8_t best_filter_idx = 0;
            int min_sum_abs_diff = 1e9;
            for (uint8_t filter_idx = 0; filter_idx < 9; ++filter_idx) {
                int current_sum_abs_diff = 0;
                for (int k = 0; k < c; ++k) {
                    size_t idx = (size_t)y * w * c + (size_t)x * c + k;
                    uint8_t l = (x == 0) ? 0 : p[idx - c];
                    uint8_t u = (y == 0) ? 0 : p[idx - (size_t)w * c];
                    uint8_t ul = (x == 0 || y == 0) ? 0 : p[idx - (size_t)w * c - c];
                    uint8_t pred = predictors[filter_idx](l, u, ul);
                    current_sum_abs_diff += std::abs((int)p[idx] - (int)pred);
                }
                if (current_sum_abs_diff < min_sum_abs_diff) {
                    min_sum_abs_diff = current_sum_abs_diff;
                    best_filter_idx = filter_idx;
                }
            }
            f[f_idx++] = best_filter_idx;
            for (int k = 0; k < c; ++k) {
                size_t idx = (size_t)y * w * c + (size_t)x * c + k;
                uint8_t l = (x == 0) ? 0 : p[idx - c];
                uint8_t u = (y == 0) ? 0 : p[idx - (size_t)w * c];
                uint8_t ul = (x == 0 || y == 0) ? 0 : p[idx - (size_t)w * c - c];
                f[f_idx++] = p[idx] - predictors[best_filter_idx](l, u, ul);
            }
        }
    }
}
Image PIFCodec::decode_core(const std::vector<uint8_t>& filtered_data, int w, int h, int c) {
    Image image={w,h,c}; image.data.resize((size_t)w*h*c); const uint8_t* f=filtered_data.data();
    uint8_t* p=image.data.data(); size_t f_idx=0;
    using PredictorFunc=std::function<uint8_t(uint8_t,uint8_t,uint8_t)>;
    PredictorFunc predictors[]={{[](uint8_t,uint8_t,uint8_t){return 0;}},{[](uint8_t l,uint8_t,uint8_t){return l;}},{[](uint8_t,uint8_t u,uint8_t){return u;}},
    {[](uint8_t,uint8_t u,uint8_t ul){return(u+ul)/2;}},{[](uint8_t l,uint8_t,uint8_t ul){return(l+ul)/2;}},{[](uint8_t l,uint8_t u,uint8_t){return(l+u)/2;}},
    paeth_predictor,median_clamp_predictor,weighted_average_predictor};
    for(int y=0;y<h;++y){for(int x=0;x<w;++x){uint8_t filter_idx=f[f_idx++]; for(int k=0;k<c;++k){
    size_t idx=(size_t)y*w*c+(size_t)x*c+k; uint8_t l=(x==0)?0:p[idx-c]; uint8_t u=(y==0)?0:p[idx-(size_t)w*c];
    uint8_t ul=(x==0||y==0)?0:p[idx-(size_t)w*c-c]; p[idx]=f[f_idx++]+predictors[filter_idx](l,u,ul);}}}
    return image;
}
std::vector<uint8_t> PIFCodec::encode_chroma(const std::vector<uint8_t>& d, int w, int h) {
    int cw=(w+1)/2,ch=(h+1)/2; Image chroma_img={w,h,1,d}; Image subsampled_img={cw,ch,1};
    subsampled_img.data.resize((size_t)cw*ch);
    for(int y=0;y<ch;++y){for(int x=0;x<cw;++x){int p_x=x*2,p_y=y*2; int sum=0,count=0;
    for(int j=0;j<2&&p_y+j<h;++j){for(int i=0;i<2&&p_x+i<w;++i){sum+=chroma_img.data[(size_t)(p_y+j)*w+(p_x+i)];count++;}}
    subsampled_img.data[(size_t)y*cw+x]=sum/count;}}
    return filter_core(subsampled_img);
}
std::vector<uint8_t> PIFCodec::decode_chroma(const std::vector<uint8_t>& d, int w, int h) {
    int cw=(w+1)/2,ch=(h+1)/2; Image subsampled=decode_core(d,cw,ch,1); Image upsampled={w,h,1};
    upsampled.data.resize((size_t)w*h);
    for(int y=0;y<h;++y){for(int x=0;x<w;++x){upsampled.data[(size_t)y*w+x]=subsampled.data[(size_t)(y/2)*cw+(x/2)];}}
    return upsampled.data;
}

PIFCodec::PIFCodec(){}
PIFCodec::~PIFCodec(){}

void PIFCodec::encode(const Image& input, const std::string& output_path, const std::string& profile_name) {
    if (PROFILES.find(profile_name) == PROFILES.end()) {
        std::cerr << "Error: Profile '" << profile_name << "' not found." << std::endl;
        return;
    }

    auto start_time = std::chrono::high_resolution_clock::now();

    const auto& profile = PROFILES.at(profile_name);
    std::vector<uint8_t> payload;
    
    const unsigned int num_threads = std::max(1u, std::thread::hardware_concurrency());
    
    if (!profile.lossless) {
        Image ycrcb_image = convert_bgr_to_ycrcb_fixed(input);
        size_t plane_size = (size_t)ycrcb_image.width * ycrcb_image.height;
        std::vector<uint8_t> y_plane(ycrcb_image.data.begin(), ycrcb_image.data.begin() + plane_size);
        std::vector<uint8_t> cr_plane(ycrcb_image.data.begin() + plane_size, ycrcb_image.data.begin() + 2 * plane_size);
        std::vector<uint8_t> cb_plane(ycrcb_image.data.begin() + 2 * plane_size, ycrcb_image.data.end());
        
        quantize(y_plane, profile.y_bits);
        quantize(cr_plane, profile.c_bits);
        quantize(cb_plane, profile.c_bits);

        Image y_image = {ycrcb_image.width, ycrcb_image.height, 1, y_plane};

        std::vector<uint8_t> filtered_y_full((size_t)y_image.width * y_image.height * (y_image.channels + 1));
        std::vector<std::thread> threads;
        int rows_per_thread = y_image.height / num_threads;
        for (unsigned int i = 0; i < num_threads; ++i) {
            int start_row = i * rows_per_thread;
            int end_row = (i == num_threads - 1) ? y_image.height : start_row + rows_per_thread;
            threads.emplace_back(&PIFCodec::filter_core_chunk, this, std::cref(y_image), start_row, end_row, std::ref(filtered_y_full));
        }
        for (auto& t : threads) { t.join(); }
        
        std::vector<uint8_t> filtered_cr = encode_chroma(cr_plane, ycrcb_image.width, ycrcb_image.height);
        std::vector<uint8_t> filtered_cb = encode_chroma(cb_plane, ycrcb_image.width, ycrcb_image.height);
        
        payload.insert(payload.end(), filtered_y_full.begin(), filtered_y_full.end());
        payload.insert(payload.end(), filtered_cr.begin(), filtered_cr.end());
        payload.insert(payload.end(), filtered_cb.begin(), filtered_cb.end());
    } else {
        Image temp_image = input;
        if (temp_image.channels >= 3) { apply_rct(temp_image); }
        
        payload.resize((size_t)temp_image.width * temp_image.height * (temp_image.channels + 1));
        std::vector<std::thread> threads;
        int rows_per_thread = temp_image.height / num_threads;
        for (unsigned int i = 0; i < num_threads; ++i) {
            int start_row = i * rows_per_thread;
            int end_row = (i == num_threads - 1) ? temp_image.height : start_row + rows_per_thread;
            threads.emplace_back(&PIFCodec::filter_core_chunk, this, std::cref(temp_image), start_row, end_row, std::ref(payload));
        }
        for (auto& t : threads) { t.join(); }
    }
    
    size_t compressed_bound = ZSTD_compressBound(payload.size());
    std::vector<uint8_t> compressed_data(compressed_bound);
    size_t compressed_size = ZSTD_compress(compressed_data.data(), compressed_bound, payload.data(), payload.size(), 22);
    if (ZSTD_isError(compressed_size)) {
        std::cerr << "Zstandard compression error: " << ZSTD_getErrorName(compressed_size) << std::endl;
        return;
    }
    compressed_data.resize(compressed_size);
    
    std::ofstream out_file(output_path, std::ios::binary);
    if (!out_file) { std::cerr << "Error: Cannot open output file." << std::endl; return; }
    
    PIFHeader header;
    memcpy(header.magic, "PIF ", 4);
    header.version = 1;
    header.width = htole32(input.width);
    header.height = htole32(input.height);
    header.channels = input.channels;
    strncpy(header.profile, profile_name.c_str(), 15);
    header.profile[15] = '\0';
    out_file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    out_file.write(reinterpret_cast<const char*>(compressed_data.data()), compressed_data.size());

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;
    std::cout << "LOG: Encoded '" << profile_name << "' in " << std::fixed << std::setprecision(3) << elapsed.count() << " seconds." << std::endl;
}

Image PIFCodec::decode(const std::string& input_path) {
    std::ifstream in_file(input_path, std::ios::binary);
    if(!in_file){std::cerr<<"Error: Cannot open input file."<<std::endl;return{};}
    PIFHeader header; in_file.read(reinterpret_cast<char*>(&header),sizeof(header));
    if(strncmp(header.magic,"PIF ",4)!=0){std::cerr<<"Error: Not a PIF file."<<std::endl;return{};}
    int w=le32toh(header.width),h=le32toh(header.height),c=header.channels; std::string profile_name_str(header.profile);
    if(PROFILES.find(profile_name_str)==PROFILES.end()){std::cerr<<"Error: Profile '"<<profile_name_str<<"' not found."<<std::endl;return{};}
    const auto& profile=PROFILES.at(profile_name_str);
    in_file.seekg(0,std::ios::end); size_t compressed_size=(size_t)in_file.tellg()-sizeof(header);
    in_file.seekg(sizeof(header),std::ios::beg); std::vector<uint8_t> compressed_data(compressed_size);
    in_file.read(reinterpret_cast<char*>(compressed_data.data()),compressed_size);
    unsigned long long const decompressed_size=ZSTD_getFrameContentSize(compressed_data.data(),compressed_size);
    if(decompressed_size==ZSTD_CONTENTSIZE_ERROR||decompressed_size==ZSTD_CONTENTSIZE_UNKNOWN){std::cerr<<"Error: Cannot get decompressed size."<<std::endl;return{};}
    std::vector<uint8_t> decompressed_data(decompressed_size); ZSTD_decompress(decompressed_data.data(),decompressed_size,compressed_data.data(),compressed_size);
    Image decoded_image;
    if(!profile.lossless){
        int chroma_w=(w+1)/2,chroma_h=(h+1)/2;
        size_t filtered_y_size=(size_t)w*h*(1+1); size_t filtered_chroma_size=(size_t)chroma_w*chroma_h*(1+1);
        auto start_it=decompressed_data.begin();
        std::vector<uint8_t> filtered_y(start_it,start_it+filtered_y_size); start_it+=filtered_y_size;
        std::vector<uint8_t> filtered_cr(start_it,start_it+filtered_chroma_size); start_it+=filtered_chroma_size;
        std::vector<uint8_t> filtered_cb(start_it,decompressed_data.end());
        Image y_image=decode_core(filtered_y,w,h,1);
        std::vector<uint8_t> cr_plane=decode_chroma(filtered_cr,w,h);
        std::vector<uint8_t> cb_plane=decode_chroma(filtered_cb,w,h);
        Image ycrcb_image={w,h,3};
        ycrcb_image.data.insert(ycrcb_image.data.end(),y_image.data.begin(),y_image.data.end());
        ycrcb_image.data.insert(ycrcb_image.data.end(),cr_plane.begin(),cr_plane.end());
        ycrcb_image.data.insert(ycrcb_image.data.end(),cb_plane.begin(),cb_plane.end());
        decoded_image=convert_ycrcb_to_bgr_fixed(ycrcb_image);
    }else{
        decoded_image=decode_core(decompressed_data,w,h,c);
        if(decoded_image.channels>=3){reverse_rct(decoded_image);}
    }
    return decoded_image;
}
# CMake-ის მინიმალური საჭირო ვერსია.
cmake_minimum_required(VERSION 3.10)

# პროექტის სახელის და ენის განსაზღვრა.
project(PIFCodec CXX)

# C++ სტანდარტის მითითება.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# კომპილატორისთვის header (.hpp) ფაილების საპოვნელი დირექტორიის მითითება.
include_directories(include)

# --- ბიბლიოთეკების პოვნა ---
# ვპოულობთ zstd.h ფაილს სისტემაში.
find_path(ZSTD_INCLUDE_DIR zstd.h)
# ვპოულობთ zstd ბიბლიოთეკას (მაგ. libzstd.so).
find_library(ZSTD_LIBRARY zstd)

# NEW: ვპოულობთ ნაკადების (Threads) ბიბლიოთეკას.
find_package(Threads REQUIRED)

# თუ Zstd ვერ ვიპოვეთ, ვაჩერებთ პროცესს შეცდომით.
if(NOT ZSTD_INCLUDE_DIR OR NOT ZSTD_LIBRARY)
    message(FATAL_ERROR "Zstd library not found. Please install libzstd-dev.")
endif()

# ვამატებთ Zstd-ის header-ების დირექტორიას include path-ებს.
include_directories(${ZSTD_INCLUDE_DIR})
# -----------------------------

# ჩვენი შესრულებადი ფაილის განსაზღვრა.
add_executable(pif_app
    src/main.cpp
    src/pif_codec.cpp
    src/image_utils.cpp
)

# ჩვენი პროგრამის დაკავშირება საჭირო ბიბლიოთეკებთან.
target_link_libraries(pif_app PRIVATE 
    ${ZSTD_LIBRARY}
    Threads::Threads # NEW: ვამატებთ ნაკადების ბიბლიოთეკას.
)

# კომპილაციის ოპტიმიზაციის დონის მითითება.
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall")

# შეტყობინება, რომელიც გამოჩნდება CMake-ის გაშვების შემდეგ.
message(STATUS "Project configured successfully. Run 'make' to build.")
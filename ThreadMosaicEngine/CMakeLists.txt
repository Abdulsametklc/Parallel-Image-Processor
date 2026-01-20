# CMakeLists.txt
# ThreadMosaicEngine C++ DLL Build Configuration
#
# NASIL DERLENIR?
# 1. Visual Studio Developer Command Prompt ac
# 2. cd ThreadMosaicEngine
# 3. mkdir build && cd build
# 4. cmake .. -G "Visual Studio 17 2022" -A x64
# 5. cmake --build . --config Release

cmake_minimum_required(VERSION 3.20)

# Proje adi ve dil
project(ThreadMosaicEngine LANGUAGES CXX)

# C++20 standardi (semaphore icin gerekli)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# AVX2 komutlari icin derleyici bayraklari
if(MSVC)
    # MSVC icin AVX2 aktif et
    add_compile_options(/arch:AVX2)
    
    # Optimizasyonlar
    add_compile_options(/O2 /Oi /GL)
    
    # Uyarilar
    add_compile_options(/W4)
    
    # Precompiled Header ayarlari
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Yupch.h")
endif()

# DLL olarak derle
add_library(ThreadMosaicEngine SHARED
    pch.h
    pch.cpp
    ThreadPool.h
    ThreadPool.cpp
    SIMDOperations.h
    SIMDOperations.cpp
    ImageProcessor.h
    ImageProcessor.cpp
    Exports.h
    Exports.cpp
)

# DLL export makrosu tanimla
target_compile_definitions(ThreadMosaicEngine PRIVATE THREADMOSAICENGINE_EXPORTS)

# Precompiled header kullan
target_precompile_headers(ThreadMosaicEngine PRIVATE pch.h)

# Linker ayarlari
if(MSVC)
    set_target_properties(ThreadMosaicEngine PROPERTIES
        LINK_FLAGS "/LTCG"
    )
endif()

# Cikti dizini
set_target_properties(ThreadMosaicEngine PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

# Yorum: DLL dosyasi build/bin/Release/ThreadMosaicEngine.dll konumunda olusur

// SIMDOperations.h
// SIMD (Single Instruction, Multiple Data) islemleri
//
// SIMD NEDIR?
// CPU'nun tek bir komutla birden fazla veri uzerinde islem yapmasidir.
// Ornegin: 8 piksel ayni anda islenebilir (AVX2 ile 256-bit register)
//
// NEDEN ONEMLI?
// Goruntu isleme gibi paralel veri islemlerinde 4-8x hiz artisi saglar.

#pragma once
#include "pch.h"

// SIMD destegi kontrol bayraklari
struct SIMDSupport {
    bool hasSSE2;      // 128-bit, 4 float ayni anda
    bool hasAVX;       // 256-bit, 8 float ayni anda
    bool hasAVX2;      // AVX + integer islemler
    bool hasAVX512;    // 512-bit, 16 float ayni anda (yeni CPU'lar)
};

class SIMDOperations {
public:
    // CPU'nun SIMD destegini kontrol et
    static SIMDSupport checkSupport();
    
    // ===== GORUNTU ISLEMLERI =====
    
    // Parlaklik ayarlama (AVX2)
    // pixels: BGRA piksel dizisi
    // count: piksel sayisi (4'un kati olmali)
    // adjustment: -255 ile +255 arasi
    static void adjustBrightness_AVX2(
        unsigned char* pixels,
        size_t count,
        int adjustment
    );
    
    // Kontrast ayarlama (AVX2)
    // factor: 0.0 = gri, 1.0 = normal, 2.0 = yuksek kontrast
    static void adjustContrast_AVX2(
        unsigned char* pixels,
        size_t count,
        float factor
    );
    
    // Grayscale donusumu (AVX2)
    // Luminosity yontemi: 0.21*R + 0.72*G + 0.07*B
    static void toGrayscale_AVX2(
        unsigned char* pixels,
        size_t count
    );
    
    // Gaussian Blur (3x3 kernel, AVX2)
    // src: kaynak piksel dizisi
    // dst: hedef piksel dizisi
    // width, height: goruntu boyutlari
    static void gaussianBlur3x3_AVX2(
        const unsigned char* src,
        unsigned char* dst,
        int width,
        int height
    );
    
    // Kenar tespiti - Sobel filtresi (AVX2)
    static void sobelEdgeDetect_AVX2(
        const unsigned char* src,
        unsigned char* dst,
        int width,
        int height
    );
    
    // ===== FALLBACK (SIMD OLMADAN) =====
    // Eski CPU'lar icin standart implementasyonlar
    
    static void adjustBrightness_Scalar(
        unsigned char* pixels,
        size_t count,
        int adjustment
    );
    
    static void adjustContrast_Scalar(
        unsigned char* pixels,
        size_t count,
        float factor
    );
    
    static void toGrayscale_Scalar(
        unsigned char* pixels,
        size_t count
    );

private:
    // Piksel degerini 0-255 arasinda tut
    static inline unsigned char clamp(int value) {
        return static_cast<unsigned char>(
            value < 0 ? 0 : (value > 255 ? 255 : value)
        );
    }
};

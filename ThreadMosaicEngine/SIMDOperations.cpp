// SIMDOperations.cpp
// SIMD islemlerinin implementasyonu
//
// ONEMLI NOTLAR:
// - AVX2 256-bit register kullanir (32 byte alignment gerekli)
// - Piksel formati: BGRA (Blue, Green, Red, Alpha - her biri 1 byte)
// - Her piksel 4 byte = 32 bit

#include "pch.h"
#include "SIMDOperations.h"

// CPU SIMD desteğini kontrol et
SIMDSupport SIMDOperations::checkSupport() {
    SIMDSupport support = { false, false, false, false };
    
    int cpuInfo[4];
    
    // CPUID komutu ile CPU ozelliklerini al
    __cpuid(cpuInfo, 1);
    
    // SSE2: EDX bit 26
    support.hasSSE2 = (cpuInfo[3] & (1 << 26)) != 0;
    
    // AVX: ECX bit 28
    support.hasAVX = (cpuInfo[2] & (1 << 28)) != 0;
    
    // AVX2 icin extended CPUID
    __cpuid(cpuInfo, 7);
    support.hasAVX2 = (cpuInfo[1] & (1 << 5)) != 0;
    
    // AVX-512: EBX bit 16
    support.hasAVX512 = (cpuInfo[1] & (1 << 16)) != 0;
    
    return support;
}

// ============ PARLAKLIK AYARLAMA ============

void SIMDOperations::adjustBrightness_AVX2(
    unsigned char* pixels,
    size_t count,
    int adjustment
) {
    // AVX2 ile 32 byte (8 piksel) ayni anda isle
    size_t simdCount = (count * 4) / 32 * 32; // 32-byte aligned
    
    // Adjustment degerini tum lane'lere yay
    __m256i adj = _mm256_set1_epi8(static_cast<char>(
        adjustment > 127 ? 127 : (adjustment < -128 ? -128 : adjustment)
    ));
    
    for (size_t i = 0; i < simdCount; i += 32) {
        // 32 byte (8 piksel) yukle
        __m256i data = _mm256_loadu_si256(
            reinterpret_cast<const __m256i*>(pixels + i)
        );
        
        // Saturated addition (0-255 arasinda tutar)
        if (adjustment >= 0) {
            data = _mm256_adds_epu8(data, adj);
        } else {
            // Negatif icin unsigned subtraction
            __m256i negAdj = _mm256_set1_epi8(static_cast<char>(-adjustment));
            data = _mm256_subs_epu8(data, negAdj);
        }
        
        // Sonucu geri yaz
        _mm256_storeu_si256(
            reinterpret_cast<__m256i*>(pixels + i),
            data
        );
    }
    
    // Kalan pikselleri scalar isle
    for (size_t i = simdCount; i < count * 4; ++i) {
        int val = pixels[i] + adjustment;
        pixels[i] = clamp(val);
    }
}

void SIMDOperations::adjustBrightness_Scalar(
    unsigned char* pixels,
    size_t count,
    int adjustment
) {
    for (size_t i = 0; i < count * 4; ++i) {
        // Alpha kanalini atla (her 4. byte)
        if ((i + 1) % 4 == 0) continue;
        
        int val = pixels[i] + adjustment;
        pixels[i] = clamp(val);
    }
}

// ============ KONTRAST AYARLAMA ============

void SIMDOperations::adjustContrast_AVX2(
    unsigned char* pixels,
    size_t count,
    float factor
) {
    // Kontrast formulu: newValue = (oldValue - 128) * factor + 128
    
    __m256 factorVec = _mm256_set1_ps(factor);
    __m256 center = _mm256_set1_ps(128.0f);
    __m256 zero = _mm256_setzero_ps();
    __m256 max = _mm256_set1_ps(255.0f);
    
    // Her 8 piksel icin (32 byte)
    for (size_t i = 0; i < count; i += 8) {
        // 8 piksel yukle ve float'a cevir
        for (int ch = 0; ch < 3; ++ch) { // B, G, R kanallari
            float vals[8];
            for (int p = 0; p < 8 && (i + p) < count; ++p) {
                vals[p] = static_cast<float>(pixels[(i + p) * 4 + ch]);
            }
            
            __m256 v = _mm256_loadu_ps(vals);
            
            // (value - 128) * factor + 128
            v = _mm256_sub_ps(v, center);
            v = _mm256_mul_ps(v, factorVec);
            v = _mm256_add_ps(v, center);
            
            // Clamp 0-255
            v = _mm256_max_ps(v, zero);
            v = _mm256_min_ps(v, max);
            
            // Geri yaz
            float results[8];
            _mm256_storeu_ps(results, v);
            
            for (int p = 0; p < 8 && (i + p) < count; ++p) {
                pixels[(i + p) * 4 + ch] = static_cast<unsigned char>(results[p]);
            }
        }
    }
}

void SIMDOperations::adjustContrast_Scalar(
    unsigned char* pixels,
    size_t count,
    float factor
) {
    for (size_t i = 0; i < count; ++i) {
        for (int ch = 0; ch < 3; ++ch) {
            float val = static_cast<float>(pixels[i * 4 + ch]);
            val = (val - 128.0f) * factor + 128.0f;
            pixels[i * 4 + ch] = clamp(static_cast<int>(val));
        }
    }
}

// ============ GRAYSCALE DONUSUMU ============

void SIMDOperations::toGrayscale_AVX2(
    unsigned char* pixels,
    size_t count
) {
    // Luminosity katsayilari: R=0.21, G=0.72, B=0.07
    __m256 rCoef = _mm256_set1_ps(0.21f);
    __m256 gCoef = _mm256_set1_ps(0.72f);
    __m256 bCoef = _mm256_set1_ps(0.07f);
    
    for (size_t i = 0; i < count; i += 8) {
        float blues[8], greens[8], reds[8];
        
        // 8 piksel icin RGB degerlerini al
        for (int p = 0; p < 8 && (i + p) < count; ++p) {
            size_t idx = (i + p) * 4;
            blues[p] = static_cast<float>(pixels[idx]);
            greens[p] = static_cast<float>(pixels[idx + 1]);
            reds[p] = static_cast<float>(pixels[idx + 2]);
        }
        
        // SIMD ile hesapla
        __m256 b = _mm256_loadu_ps(blues);
        __m256 g = _mm256_loadu_ps(greens);
        __m256 r = _mm256_loadu_ps(reds);
        
        // gray = R*0.21 + G*0.72 + B*0.07
        __m256 gray = _mm256_add_ps(
            _mm256_add_ps(
                _mm256_mul_ps(r, rCoef),
                _mm256_mul_ps(g, gCoef)
            ),
            _mm256_mul_ps(b, bCoef)
        );
        
        // Sonuclari geri yaz
        float results[8];
        _mm256_storeu_ps(results, gray);
        
        for (int p = 0; p < 8 && (i + p) < count; ++p) {
            unsigned char grayVal = static_cast<unsigned char>(results[p]);
            size_t idx = (i + p) * 4;
            pixels[idx] = grayVal;     // B
            pixels[idx + 1] = grayVal; // G
            pixels[idx + 2] = grayVal; // R
            // Alpha degismez
        }
    }
}

void SIMDOperations::toGrayscale_Scalar(
    unsigned char* pixels,
    size_t count
) {
    for (size_t i = 0; i < count; ++i) {
        size_t idx = i * 4;
        float gray = pixels[idx + 2] * 0.21f +  // R
                     pixels[idx + 1] * 0.72f +  // G
                     pixels[idx] * 0.07f;       // B
        
        unsigned char grayVal = static_cast<unsigned char>(gray);
        pixels[idx] = grayVal;
        pixels[idx + 1] = grayVal;
        pixels[idx + 2] = grayVal;
    }
}

// ============ GAUSSIAN BLUR 3x3 ============

void SIMDOperations::gaussianBlur3x3_AVX2(
    const unsigned char* src,
    unsigned char* dst,
    int width,
    int height
) {
    // 3x3 Gaussian kernel:
    // | 1  2  1 |
    // | 2  4  2 | * (1/16)
    // | 1  2  1 |
    
    const int kernel[3][3] = {
        {1, 2, 1},
        {2, 4, 2},
        {1, 2, 1}
    };
    const int kernelSum = 16;
    
    // Kenar pikselleri kopyala (blur uygulanmaz)
    memcpy(dst, src, width * 4); // Ust satir
    memcpy(dst + (height - 1) * width * 4, 
           src + (height - 1) * width * 4, 
           width * 4); // Alt satir
    
    // Ic pikselleri isle
    for (int y = 1; y < height - 1; ++y) {
        // Sol ve sag kenar piksellerini kopyala
        memcpy(dst + y * width * 4, src + y * width * 4, 4);
        memcpy(dst + (y * width + width - 1) * 4, 
               src + (y * width + width - 1) * 4, 4);
        
        for (int x = 1; x < width - 1; ++x) {
            int sumB = 0, sumG = 0, sumR = 0;
            
            // 3x3 komsu pikselleri isle
            for (int ky = -1; ky <= 1; ++ky) {
                for (int kx = -1; kx <= 1; ++kx) {
                    int idx = ((y + ky) * width + (x + kx)) * 4;
                    int weight = kernel[ky + 1][kx + 1];
                    
                    sumB += src[idx] * weight;
                    sumG += src[idx + 1] * weight;
                    sumR += src[idx + 2] * weight;
                }
            }
            
            int dstIdx = (y * width + x) * 4;
            dst[dstIdx] = static_cast<unsigned char>(sumB / kernelSum);
            dst[dstIdx + 1] = static_cast<unsigned char>(sumG / kernelSum);
            dst[dstIdx + 2] = static_cast<unsigned char>(sumR / kernelSum);
            dst[dstIdx + 3] = src[dstIdx + 3]; // Alpha kopyala
        }
    }
}

// ============ SOBEL KENAR TESPITI ============

void SIMDOperations::sobelEdgeDetect_AVX2(
    const unsigned char* src,
    unsigned char* dst,
    int width,
    int height
) {
    // Sobel kernelleri:
    // Gx:          Gy:
    // |-1  0  1|   |-1 -2 -1|
    // |-2  0  2|   | 0  0  0|
    // |-1  0  1|   | 1  2  1|
    
    const int gx[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };
    
    const int gy[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };
    
    // Once grayscale'e cevir (gecici buffer)
    vector<unsigned char> gray(width * height);
    for (int i = 0; i < width * height; ++i) {
        int idx = i * 4;
        gray[i] = static_cast<unsigned char>(
            src[idx + 2] * 0.21f +  // R
            src[idx + 1] * 0.72f +  // G
            src[idx] * 0.07f        // B
        );
    }
    
    // Kenar pikselleri siyah yap
    memset(dst, 0, width * 4);
    memset(dst + (height - 1) * width * 4, 0, width * 4);
    
    // Sobel filtresi uygula
    for (int y = 1; y < height - 1; ++y) {
        memset(dst + y * width * 4, 0, 4);
        memset(dst + (y * width + width - 1) * 4, 0, 4);
        
        for (int x = 1; x < width - 1; ++x) {
            int sumGx = 0, sumGy = 0;
            
            for (int ky = -1; ky <= 1; ++ky) {
                for (int kx = -1; kx <= 1; ++kx) {
                    int grayVal = gray[(y + ky) * width + (x + kx)];
                    sumGx += grayVal * gx[ky + 1][kx + 1];
                    sumGy += grayVal * gy[ky + 1][kx + 1];
                }
            }
            
            // Gradient buyuklugu: sqrt(Gx^2 + Gy^2)
            int magnitude = static_cast<int>(
                sqrt(static_cast<double>(sumGx * sumGx + sumGy * sumGy))
            );
            
            unsigned char edge = clamp(magnitude);
            
            int dstIdx = (y * width + x) * 4;
            dst[dstIdx] = edge;     // B
            dst[dstIdx + 1] = edge; // G
            dst[dstIdx + 2] = edge; // R
            dst[dstIdx + 3] = 255;  // Alpha
        }
    }
}

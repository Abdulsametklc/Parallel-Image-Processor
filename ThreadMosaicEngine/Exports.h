// Exports.h
// DLL Export Fonksiyonlari
//
// Bu dosya, C# (WPF) tarafindan cagrilabilecek
// C-style fonksiyonlari tanimlar.
//
// NEDEN C-STYLE?
// C++ siniflarini dogrudan C#'tan cagiramayiz.
// C-style fonksiyonlar name-mangling yapmaz ve
// P/Invoke ile kolayca cagrilabilir.

#pragma once

// DLL Export makrosu
#ifdef THREADMOSAICENGINE_EXPORTS
    #define ENGINE_API __declspec(dllexport)
#else
    #define ENGINE_API __declspec(dllimport)
#endif

// C linkage icin extern "C"
extern "C" {
    // ============ MOTOR YONETIMI ============
    
    // Motoru baslat
    // threadCount: 0 = otomatik (CPU cekirdek sayisi)
    // blockSize: Her blogun piksel boyutu
    // Dondurur: Motor handle (pointer)
    ENGINE_API void* Engine_Create(int threadCount, int blockSize);
    
    // Motoru yok et
    ENGINE_API void Engine_Destroy(void* engine);
    
    // ============ GORUNTU ISLEMLERI ============
    
    // Islem turleri
    // 0 = Brightness, 1 = Contrast, 2 = Grayscale
    // 3 = GaussianBlur, 4 = SobelEdge
    
    // Goruntu isle
    // pixels: BGRA piksel dizisi (4 byte per pixel)
    // width, height: Goruntu boyutlari
    // operationType: Islem turu (0-4)
    // value: Islem parametresi (brightness: -255 to 255, contrast: 0.0 to 3.0)
    ENGINE_API void Engine_ProcessImage(
        void* engine,
        unsigned char* pixels,
        int width,
        int height,
        int operationType,
        float value
    );
    
    // Islemin bitmesini bekle
    ENGINE_API void Engine_WaitForCompletion(void* engine);
    
    // ============ CALLBACK ============
    
    // Durum callback'i tanimla
    // StatusCallback fonksiyonu her blok islendikten sonra cagrilir
    typedef void (*StatusCallbackFunc)(
        int blockId,
        int threadId,
        int coreId,
        int isProcessing,
        double progress,
        long long startTime,
        long long endTime
    );
    
    ENGINE_API void Engine_SetStatusCallback(
        void* engine,
        StatusCallbackFunc callback
    );
    
    // ============ ISTATISTIKLER ============
    
    // Toplam blok sayisi
    ENGINE_API int Engine_GetTotalBlocks(void* engine);
    
    // Islenmis blok sayisi
    ENGINE_API int Engine_GetProcessedBlocks(void* engine);
    
    // Ilerleme (0.0 - 1.0)
    ENGINE_API double Engine_GetProgress(void* engine);
    
    // Gecen sure (milisaniye)
    ENGINE_API long long Engine_GetElapsedMs(void* engine);
    
    // ============ SISTEM BILGISI ============
    
    // CPU cekirdek sayisi
    ENGINE_API int System_GetCoreCount();
    
    // SIMD destegi
    ENGINE_API int System_HasSSE2();
    ENGINE_API int System_HasAVX();
    ENGINE_API int System_HasAVX2();
    ENGINE_API int System_HasAVX512();
}

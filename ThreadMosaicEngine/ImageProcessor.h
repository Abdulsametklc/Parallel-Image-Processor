// ImageProcessor.h
// Goruntu Isleme Motoru
//
// Bu sinif buyuk goruntuleri bloklara ayirip
// paralel olarak isler. ThreadPool ve SIMD kullanir.

#pragma once
#include "pch.h"
#include "ThreadPool.h"
#include "SIMDOperations.h"

// Goruntu blogu bilgisi
struct ImageBlock {
    int id;                    // Blok numarasi
    int x, y;                  // Blok baslangic koordinati
    int width, height;         // Blok boyutu
    unsigned char* data;       // Piksel verisi (paylasilmis bellek)
    size_t dataOffset;         // Ana goruntudeki offset
};

// Islem turleri
enum class ProcessingType {
    Brightness,
    Contrast,
    Grayscale,
    GaussianBlur,
    SobelEdge
};

// Islem parametreleri
struct ProcessingParams {
    ProcessingType type;
    float value;               // Brightness/Contrast degeri
};

// Bellek havuzu - dinamik bellek tahsisini minimize eder
class MemoryPool {
public:
    explicit MemoryPool(size_t blockSize, size_t blockCount);
    ~MemoryPool();
    
    // Bellekten bir blok al
    unsigned char* acquire();
    
    // Blogu geri ver
    void release(unsigned char* block);
    
private:
    vector<unsigned char*> freeBlocks;
    vector<unsigned char*> allBlocks;
    mutex poolMutex;
    size_t blockSize;
};

// Ana goruntu isleyici sinif
class ImageProcessor {
public:
    // Constructor: thread sayisi ve blok boyutu
    ImageProcessor(int threadCount = 0, int blockSize = 256);
    ~ImageProcessor();
    
    // Kopyalama engelle
    ImageProcessor(const ImageProcessor&) = delete;
    ImageProcessor& operator=(const ImageProcessor&) = delete;
    
    // ===== ANA ISLEM FONKSIYONLARI =====
    
    // Goruntuyu isle
    // pixels: BGRA piksel dizisi
    // width, height: goruntu boyutlari
    // params: islem parametreleri
    void process(
        unsigned char* pixels,
        int width,
        int height,
        const ProcessingParams& params
    );
    
    // Islemin bitmesini bekle
    void waitForCompletion();
    
    // ===== CALLBACK VE DURUM =====
    
    // Durum callback'i ayarla (WPF icin)
    void setStatusCallback(StatusCallback callback);
    
    // Islem istatistikleri
    int getTotalBlocks() const { return totalBlocks; }
    int getProcessedBlocks() const { return processedBlocks.load(); }
    double getProgress() const;
    long long getElapsedMs() const;
    
    // SIMD desteği
    SIMDSupport getSIMDSupport() const { return simdSupport; }
    
private:
    // Goruntuyu bloklara ayir
    vector<ImageBlock> divideIntoBlocks(
        unsigned char* pixels,
        int width,
        int height
    );
    
    // Tek bir blogu isle
    void processBlock(
        ImageBlock& block,
        int imageWidth,
        const ProcessingParams& params
    );
    
    // Thread havuzu
    unique_ptr<ThreadPool> threadPool;
    
    // Bellek havuzu (Gaussian Blur icin gecici bufferlar)
    unique_ptr<MemoryPool> memoryPool;
    
    // Ayarlar
    int blockSize;          // Her blogun piksel boyutu
    int threadCount;        // Thread sayisi
    
    // Durum takibi
    int totalBlocks;
    atomic<int> processedBlocks;
    steady_clock::time_point startTime;
    
    // SIMD desteği
    SIMDSupport simdSupport;
    
    // Senkronizasyon
    mutex processingMutex;
    
    // Bellek erisimi icin semaphore
    // Ayni anda MAX_CONCURRENT_BLOCKS kadar blok islenir
    static constexpr int MAX_CONCURRENT_BLOCKS = 16;
    counting_semaphore<MAX_CONCURRENT_BLOCKS> blockSemaphore{MAX_CONCURRENT_BLOCKS};
};

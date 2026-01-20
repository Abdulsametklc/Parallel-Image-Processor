// ImageProcessor.cpp
// Goruntu Isleme Motoru Implementasyonu

#include "pch.h"
#include "ImageProcessor.h"

// ============ MEMORY POOL ============

MemoryPool::MemoryPool(size_t blockSize, size_t blockCount)
    : blockSize(blockSize)
{
    // Onceden bellek bloklari tahsis et
    for (size_t i = 0; i < blockCount; ++i) {
        // 32-byte aligned bellek (AVX2 icin gerekli)
        unsigned char* block = static_cast<unsigned char*>(
            _aligned_malloc(blockSize, 32)
        );
        
        if (block) {
            allBlocks.push_back(block);
            freeBlocks.push_back(block);
        }
    }
}

MemoryPool::~MemoryPool() {
    for (unsigned char* block : allBlocks) {
        _aligned_free(block);
    }
}

unsigned char* MemoryPool::acquire() {
    unique_lock<mutex> lock(poolMutex);
    
    if (freeBlocks.empty()) {
        // Havuz bos, yeni blok olustur
        unsigned char* block = static_cast<unsigned char*>(
            _aligned_malloc(blockSize, 32)
        );
        allBlocks.push_back(block);
        return block;
    }
    
    unsigned char* block = freeBlocks.back();
    freeBlocks.pop_back();
    return block;
}

void MemoryPool::release(unsigned char* block) {
    unique_lock<mutex> lock(poolMutex);
    freeBlocks.push_back(block);
}

// ============ IMAGE PROCESSOR ============

ImageProcessor::ImageProcessor(int threadCount, int blockSize)
    : blockSize(blockSize)
    , totalBlocks(0)
    , processedBlocks(0)
{
    // Thread sayisi belirtilmemisse CPU cekirdek sayisi kadar
    this->threadCount = threadCount > 0 
        ? threadCount 
        : static_cast<int>(thread::hardware_concurrency());
    
    // Thread Pool olustur
    threadPool = make_unique<ThreadPool>(this->threadCount);
    
    // Memory Pool olustur (her blok icin maksimum 4MB)
    size_t maxBlockBytes = blockSize * blockSize * 4; // BGRA
    memoryPool = make_unique<MemoryPool>(maxBlockBytes, this->threadCount * 2);
    
    // SIMD destegini kontrol et
    simdSupport = SIMDOperations::checkSupport();
}

ImageProcessor::~ImageProcessor() {
    // Thread Pool ve Memory Pool unique_ptr ile otomatik temizlenir
}

void ImageProcessor::setStatusCallback(StatusCallback callback) {
    threadPool->setStatusCallback(callback);
}

vector<ImageBlock> ImageProcessor::divideIntoBlocks(
    unsigned char* pixels,
    int width,
    int height
) {
    vector<ImageBlock> blocks;
    
    int blockId = 0;
    
    // Goruntuyu grid seklinde bloklara bol
    for (int y = 0; y < height; y += blockSize) {
        for (int x = 0; x < width; x += blockSize) {
            ImageBlock block;
            block.id = blockId++;
            block.x = x;
            block.y = y;
            
            // Blok boyutu (kenar bloklari daha kucuk olabilir)
            block.width = min(blockSize, width - x);
            block.height = min(blockSize, height - y);
            
            // Veri offseti (ilk piksel)
            block.dataOffset = (y * width + x) * 4;
            block.data = pixels + block.dataOffset;
            
            blocks.push_back(block);
        }
    }
    
    return blocks;
}

void ImageProcessor::processBlock(
    ImageBlock& block,
    int imageWidth,
    const ProcessingParams& params
) {
    // Semaphore ile esZamanli blok sayisini sinirla
    // Bu memory bandwidth'i korur ve cache thrashing'i onler
    blockSemaphore.acquire();
    
    // Blogun piksel sayisi
    size_t pixelCount = block.width * block.height;
    
    // Gecici buffer al (blur/edge icin gerekli)
    unsigned char* tempBuffer = nullptr;
    if (params.type == ProcessingType::GaussianBlur || 
        params.type == ProcessingType::SobelEdge) {
        tempBuffer = memoryPool->acquire();
    }
    
    // Blok verilerini kopyala (satir satir, cunku goruntu surekli degil)
    vector<unsigned char> blockData(pixelCount * 4);
    for (int row = 0; row < block.height; ++row) {
        size_t srcOffset = (block.y + row) * imageWidth * 4 + block.x * 4;
        size_t dstOffset = row * block.width * 4;
        memcpy(
            blockData.data() + dstOffset,
            block.data - block.dataOffset + srcOffset,
            block.width * 4
        );
    }
    
    // Islemi uygula
    switch (params.type) {
        case ProcessingType::Brightness:
            if (simdSupport.hasAVX2) {
                SIMDOperations::adjustBrightness_AVX2(
                    blockData.data(), pixelCount, 
                    static_cast<int>(params.value)
                );
            } else {
                SIMDOperations::adjustBrightness_Scalar(
                    blockData.data(), pixelCount, 
                    static_cast<int>(params.value)
                );
            }
            break;
            
        case ProcessingType::Contrast:
            if (simdSupport.hasAVX2) {
                SIMDOperations::adjustContrast_AVX2(
                    blockData.data(), pixelCount, params.value
                );
            } else {
                SIMDOperations::adjustContrast_Scalar(
                    blockData.data(), pixelCount, params.value
                );
            }
            break;
            
        case ProcessingType::Grayscale:
            if (simdSupport.hasAVX2) {
                SIMDOperations::toGrayscale_AVX2(blockData.data(), pixelCount);
            } else {
                SIMDOperations::toGrayscale_Scalar(blockData.data(), pixelCount);
            }
            break;
            
        case ProcessingType::GaussianBlur:
            SIMDOperations::gaussianBlur3x3_AVX2(
                blockData.data(), tempBuffer,
                block.width, block.height
            );
            // Sonucu kopyala
            memcpy(blockData.data(), tempBuffer, pixelCount * 4);
            break;
            
        case ProcessingType::SobelEdge:
            SIMDOperations::sobelEdgeDetect_AVX2(
                blockData.data(), tempBuffer,
                block.width, block.height
            );
            memcpy(blockData.data(), tempBuffer, pixelCount * 4);
            break;
    }
    
    // Sonucu geri yaz
    for (int row = 0; row < block.height; ++row) {
        size_t srcOffset = row * block.width * 4;
        size_t dstOffset = (block.y + row) * imageWidth * 4 + block.x * 4;
        memcpy(
            block.data - block.dataOffset + dstOffset,
            blockData.data() + srcOffset,
            block.width * 4
        );
    }
    
    // Gecici buffer'i serbest birak
    if (tempBuffer) {
        memoryPool->release(tempBuffer);
    }
    
    // Islem sayacini artir
    ++processedBlocks;
    
    // Semaphore'u serbest birak
    blockSemaphore.release();
}

void ImageProcessor::process(
    unsigned char* pixels,
    int width,
    int height,
    const ProcessingParams& params
) {
    unique_lock<mutex> lock(processingMutex);
    
    // Baslangic zamani
    startTime = steady_clock::now();
    processedBlocks = 0;
    
    // Goruntuyu bloklara bol
    vector<ImageBlock> blocks = divideIntoBlocks(pixels, width, height);
    totalBlocks = static_cast<int>(blocks.size());
    
    // Her blogu thread pool'a ekle
    for (ImageBlock& block : blocks) {
        threadPool->enqueue(
            [this, block, width, params]() mutable {
                processBlock(block, width, params);
            },
            block.id
        );
    }
}

void ImageProcessor::waitForCompletion() {
    threadPool->waitAll();
}

double ImageProcessor::getProgress() const {
    if (totalBlocks == 0) return 0.0;
    return static_cast<double>(processedBlocks.load()) / totalBlocks;
}

long long ImageProcessor::getElapsedMs() const {
    auto now = steady_clock::now();
    return duration_cast<milliseconds>(now - startTime).count();
}

// Exports.cpp
// DLL Export Fonksiyonlarinin Implementasyonu

#include "pch.h"
#include "Exports.h"
#include "ImageProcessor.h"
#include "SIMDOperations.h"

// Global callback wrapper
// C# tarafindaki callback'i C++ StatusCallback'e cevirir
static StatusCallbackFunc g_statusCallback = nullptr;

void StatusCallbackWrapper(ProcessingStatus status) {
    if (g_statusCallback) {
        g_statusCallback(
            status.blockId,
            status.threadId,
            status.coreId,
            status.isProcessing ? 1 : 0,
            status.progress,
            status.startTime,
            status.endTime
        );
    }
}

// ============ MOTOR YONETIMI ============

ENGINE_API void* Engine_Create(int threadCount, int blockSize) {
    try {
        ImageProcessor* processor = new ImageProcessor(threadCount, blockSize);
        return static_cast<void*>(processor);
    }
    catch (...) {
        return nullptr;
    }
}

ENGINE_API void Engine_Destroy(void* engine) {
    if (engine) {
        ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
        delete processor;
    }
}

// ============ GORUNTU ISLEMLERI ============

ENGINE_API void Engine_ProcessImage(
    void* engine,
    unsigned char* pixels,
    int width,
    int height,
    int operationType,
    float value
) {
    if (!engine || !pixels) return;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    
    ProcessingParams params;
    params.value = value;
    
    switch (operationType) {
        case 0: params.type = ProcessingType::Brightness; break;
        case 1: params.type = ProcessingType::Contrast; break;
        case 2: params.type = ProcessingType::Grayscale; break;
        case 3: params.type = ProcessingType::GaussianBlur; break;
        case 4: params.type = ProcessingType::SobelEdge; break;
        default: params.type = ProcessingType::Brightness; break;
    }
    
    processor->process(pixels, width, height, params);
}

ENGINE_API void Engine_WaitForCompletion(void* engine) {
    if (!engine) return;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    processor->waitForCompletion();
}

// ============ CALLBACK ============

ENGINE_API void Engine_SetStatusCallback(
    void* engine,
    StatusCallbackFunc callback
) {
    if (!engine) return;
    
    g_statusCallback = callback;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    
    if (callback) {
        processor->setStatusCallback(StatusCallbackWrapper);
    } else {
        processor->setStatusCallback(nullptr);
    }
}

// ============ ISTATISTIKLER ============

ENGINE_API int Engine_GetTotalBlocks(void* engine) {
    if (!engine) return 0;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    return processor->getTotalBlocks();
}

ENGINE_API int Engine_GetProcessedBlocks(void* engine) {
    if (!engine) return 0;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    return processor->getProcessedBlocks();
}

ENGINE_API double Engine_GetProgress(void* engine) {
    if (!engine) return 0.0;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    return processor->getProgress();
}

ENGINE_API long long Engine_GetElapsedMs(void* engine) {
    if (!engine) return 0;
    
    ImageProcessor* processor = static_cast<ImageProcessor*>(engine);
    return processor->getElapsedMs();
}

// ============ SISTEM BILGISI ============

ENGINE_API int System_GetCoreCount() {
    return static_cast<int>(thread::hardware_concurrency());
}

ENGINE_API int System_HasSSE2() {
    SIMDSupport support = SIMDOperations::checkSupport();
    return support.hasSSE2 ? 1 : 0;
}

ENGINE_API int System_HasAVX() {
    SIMDSupport support = SIMDOperations::checkSupport();
    return support.hasAVX ? 1 : 0;
}

ENGINE_API int System_HasAVX2() {
    SIMDSupport support = SIMDOperations::checkSupport();
    return support.hasAVX2 ? 1 : 0;
}

ENGINE_API int System_HasAVX512() {
    SIMDSupport support = SIMDOperations::checkSupport();
    return support.hasAVX512 ? 1 : 0;
}

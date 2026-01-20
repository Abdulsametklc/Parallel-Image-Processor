// ThreadPool.cpp
// Thread Pool implementasyonu
// 
// Bu dosya, modern C++ ozelliklerini kullanarak
// verimli bir is parcacigi havuzu saglar.

#include "pch.h"
#include "ThreadPool.h"

// Constructor: Thread havuzunu baslatir
ThreadPool::ThreadPool(size_t threadCount)
    : stopFlag(false)
    , activeTasks(0)
    , statusCallback(nullptr)
{
    // CPU cekirdek sayisi kadar thread olustur (veya belirtilen sayi)
    for (size_t i = 0; i < threadCount; ++i) {
        // Her worker thread'i baslat
        // Lambda fonksiyon ile workerFunction'a index gonder
        workers.emplace_back([this, i]() {
            this->workerFunction(static_cast<int>(i));
        });
    }
}

// Destructor: Tum thread'leri guvenli sekilde sonlandir
ThreadPool::~ThreadPool() {
    // Durdurma bayragi set et
    {
        unique_lock<mutex> lock(queueMutex);
        stopFlag = true;
    }
    
    // Tum bekleyen thread'leri uyandir
    condition.notify_all();
    
    // Her thread'in bitmesini bekle
    for (thread& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

// Worker thread'in ana dongusu
void ThreadPool::workerFunction(int threadIndex) {
    while (true) {
        function<void()> task;
        int blockId = -1;
        
        // Kritik bolge: Kuyruktan gorev al
        {
            unique_lock<mutex> lock(queueMutex);
            
            // Gorev gelene kadar veya durma sinyaline kadar bekle
            condition.wait(lock, [this]() {
                return stopFlag || !taskQueue.empty();
            });
            
            // Durma sinyali ve kuyruk bos ise cik
            if (stopFlag && taskQueue.empty()) {
                return;
            }
            
            // Kuyruktan gorevi al
            auto taskPair = move(taskQueue.front());
            taskQueue.pop();
            task = move(taskPair.first);
            blockId = taskPair.second;
        }
        
        // Aktif gorev sayisini artir
        ++activeTasks;
        
        // CPU cekirdek ID'sini al (Windows API)
        int coreId = static_cast<int>(GetCurrentProcessorNumber());
        
        // Islem basladi callback'i gonder
        if (statusCallback) {
            ProcessingStatus status;
            status.blockId = blockId;
            status.threadId = threadIndex;
            status.coreId = coreId;
            status.isProcessing = true;
            status.progress = 0.0;
            status.startTime = duration_cast<milliseconds>(
                steady_clock::now().time_since_epoch()
            ).count();
            status.endTime = 0;
            
            unique_lock<mutex> cbLock(callbackMutex);
            statusCallback(status);
        }
        
        // Gorevi calistir
        auto startTime = steady_clock::now();
        task();
        auto endTime = steady_clock::now();
        
        // Islem bitti callback'i gonder
        if (statusCallback) {
            ProcessingStatus status;
            status.blockId = blockId;
            status.threadId = threadIndex;
            status.coreId = coreId;
            status.isProcessing = false;
            status.progress = 1.0;
            status.startTime = duration_cast<milliseconds>(
                startTime.time_since_epoch()
            ).count();
            status.endTime = duration_cast<milliseconds>(
                endTime.time_since_epoch()
            ).count();
            
            unique_lock<mutex> cbLock(callbackMutex);
            statusCallback(status);
        }
        
        // Aktif gorev sayisini azalt
        --activeTasks;
    }
}

// Kuyruga yeni gorev ekle
void ThreadPool::enqueue(function<void()> task, int blockId) {
    {
        unique_lock<mutex> lock(queueMutex);
        
        // Havuz durdurulduysa gorev ekleme
        if (stopFlag) {
            throw runtime_error("ThreadPool durduruldu, gorev eklenemez!");
        }
        
        // Gorevi kuyruga ekle
        taskQueue.emplace(move(task), blockId);
    }
    
    // Bir worker thread'i uyandir
    condition.notify_one();
}

// Tum gorevlerin tamamlanmasini bekle
void ThreadPool::waitAll() {
    while (true) {
        {
            unique_lock<mutex> lock(queueMutex);
            if (taskQueue.empty() && activeTasks == 0) {
                return;
            }
        }
        // Kisa bir sure bekle (busy-wait onleme)
        this_thread::sleep_for(milliseconds(1));
    }
}

// Callback fonksiyonunu ayarla
void ThreadPool::setStatusCallback(StatusCallback callback) {
    unique_lock<mutex> lock(callbackMutex);
    statusCallback = callback;
}

// Aktif thread sayisini dondur
size_t ThreadPool::getActiveThreadCount() const {
    return activeTasks.load();
}

// Bekleyen gorev sayisini dondur
size_t ThreadPool::getPendingTaskCount() const {
    // Not: Bu fonksiyon thread-safe degil, yaklasik deger verir
    return taskQueue.size();
}

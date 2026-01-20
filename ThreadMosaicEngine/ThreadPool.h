// ThreadPool.h
// Is Parcacigi Havuzu - Thread Pool Pattern
// 
// NEDEN THREAD POOL?
// Her goruntu blogu icin yeni thread olusturmak pahalidir (context switch overhead).
// Bunun yerine onceden belirli sayida thread olusturulur ve gorevler kuyruga eklenir.
// Thread'ler kuyruktan gorev alip isler - bu cok daha verimlidir.

#pragma once
#include "pch.h"

// ProcessingStatus: Her blogun islenme durumunu tutar
// WPF tarafinda gorsellestirme icin kullanilir
struct ProcessingStatus {
    int blockId;           // Hangi blok isleniyor
    int threadId;          // Hangi thread tarafindan
    int coreId;            // Hangi CPU cekirdeGinde
    bool isProcessing;     // Islem devam ediyor mu
    double progress;       // 0.0 - 1.0 arasi ilerleme
    long long startTime;   // Islem baslangic zamani (ms)
    long long endTime;     // Islem bitis zamani (ms)
};

// Callback tipi: C# tarafina durum guncellemesi gondermek icin
typedef void (*StatusCallback)(ProcessingStatus status);

class ThreadPool {
public:
    // Constructor: threadCount kadar worker thread olusturur
    explicit ThreadPool(size_t threadCount);
    
    // Destructor: Tum thread'leri guvenli sekilde sonlandirir
    ~ThreadPool();
    
    // Kopyalama ve tasimayi engelle (RAII pattern)
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    
    // Yeni gorev kuyruga ekle
    // task: Calistirilacak fonksiyon
    // blockId: Hangi goruntu blogu icin
    void enqueue(function<void()> task, int blockId);
    
    // Tum gorevlerin bitmesini bekle
    void waitAll();
    
    // Durum callback'i ayarla (C# tarafina bildirim icin)
    void setStatusCallback(StatusCallback callback);
    
    // Istatistikler
    size_t getActiveThreadCount() const;
    size_t getPendingTaskCount() const;

private:
    // Worker thread'lerin calistigi ana fonksiyon
    void workerFunction(int threadIndex);
    
    // Thread koleksiyonu
    vector<thread> workers;
    
    // Gorev kuyrugu: <fonksiyon, blockId> ciftleri
    queue<pair<function<void()>, int>> taskQueue;
    
    // Senkronizasyon mekanizmalari
    mutex queueMutex;             // Kuyruk erisimini korur
    condition_variable condition; // Thread'leri uyandirir
    
    // Kontrol bayraklari (atomic = thread-safe)
    atomic<bool> stopFlag;        // Havuzu durdur
    atomic<size_t> activeTasks;   // Aktif gorev sayisi
    
    // C# callback
    StatusCallback statusCallback;
    mutex callbackMutex;          // Callback cagrilarini korur
};

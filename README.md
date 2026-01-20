# 🧵 ThreadMosaic

**Multithreaded Image Processing Engine / Çok İş Parçacıklı Görüntü İşleme Motoru**

[🇬🇧 English](#english) | [🇹🇷 Türkçe](#türkçe)

![.NET](https://img.shields.io/badge/.NET-8.0-512BD4?style=for-the-badge&logo=dotnet)
![C++](https://img.shields.io/badge/C++-20-00599C?style=for-the-badge&logo=cplusplus)
![WPF](https://img.shields.io/badge/WPF-Windows-0078D6?style=for-the-badge&logo=windows)

---

## 📸 Screenshots / Ekran Görüntüleri

![Ana Ekran](resim.png)
![İşlem Sırasında](resim2.png)

---

# English

## 🎯 What is ThreadMosaic?

ThreadMosaic is a high-performance image processing application that processes large images (8K, satellite imagery) using multiple CPU cores simultaneously. It demonstrates real-time visualization of how modern CPUs handle parallel workloads.

### Key Features

- 🚀 **Fast Processing** - Process 8K images in milliseconds
- 🎨 **Real-time Visualization** - Watch which CPU core processes which image block
- 🔧 **Multiple Operations** - Brightness, Contrast, Grayscale, Blur, Edge Detection
- 💻 **Hardware Optimization** - Uses SIMD (AVX2) for maximum performance

## 🏗️ How It Works

1. The image is divided into small blocks (e.g., 256x256 pixels)
2. Each block is assigned to a different CPU core
3. All cores work in parallel to process the image
4. You can watch the progress in real-time through the colored grid

## 🔧 Technologies

| Component | Technology |
|-----------|------------|
| **Processing Engine** | C++20, Thread Pool, SIMD |
| **User Interface** | WPF, .NET 8 |
| **Inter-language Communication** | P/Invoke |

## 🚀 Quick Start

```powershell
cd ThreadMosaicUI
dotnet run
```

## 🎮 How to Use

1. Click **Load Image** and select an image
2. Choose an operation (Brightness, Contrast, etc.)
3. Adjust the slider for intensity
4. Click **Start Processing**
5. Watch the grid - each color represents a different CPU core!

---

# Türkçe

## 🎯 ThreadMosaic Nedir?

ThreadMosaic, büyük boyutlu görüntüleri (8K, uydu görüntüleri) birden fazla CPU çekirdeğini aynı anda kullanarak işleyen yüksek performanslı bir görüntü işleme uygulamasıdır. Modern işlemcilerin paralel iş yüklerini nasıl yönettiğini gerçek zamanlı olarak görselleştirir.

### Öne Çıkan Özellikler

- 🚀 **Hızlı İşleme** - 8K görüntüleri milisaniyeler içinde işler
- 🎨 **Gerçek Zamanlı Görselleştirme** - Hangi CPU'nun hangi bloğu işlediğini izleyin
- 🔧 **Çoklu İşlem Desteği** - Parlaklık, Kontrast, Gri Tonlama, Bulanıklaştırma, Kenar Tespiti
- � **Donanım Optimizasyonu** - Maksimum performans için SIMD (AVX2) kullanır

## 🏗️ Nasıl Çalışır?

1. Görüntü küçük bloklara bölünür (örn: 256x256 piksel)
2. Her blok farklı bir CPU çekirdeğine atanır
3. Tüm çekirdekler paralel olarak görüntüyü işler
4. İlerlemeyi renkli grid üzerinden gerçek zamanlı izleyebilirsiniz

## 🔧 Kullanılan Teknolojiler

| Bileşen | Teknoloji |
|---------|-----------|
| **İşleme Motoru** | C++20, Thread Pool, SIMD |
| **Kullanıcı Arayüzü** | WPF, .NET 8 |
| **Diller Arası İletişim** | P/Invoke |

## 🚀 Hızlı Başlangıç

```powershell
cd ThreadMosaicUI
dotnet run
```

## 🎮 Nasıl Kullanılır?

1. **Load Image** ile bir görüntü seçin
2. İşlem türünü seçin (Parlaklık, Kontrast, vb.)
3. Slider ile yoğunluğu ayarlayın
4. **Start Processing** butonuna tıklayın
5. Grid'i izleyin - her renk farklı bir CPU çekirdeğini temsil eder!

---

## 📊 Performance / Performans

| Image Size | Time |
|------------|------|
| 1920x1080 (FHD) | ~20ms |
| 3840x2160 (4K) | ~60ms |
| 7680x4320 (8K) | ~200ms |

---

## 📁 Project Structure / Proje Yapısı

```
ThreadMosaic/
├── ThreadMosaicEngine/    # C++ Processing Engine
├── ThreadMosaicUI/        # WPF Application
└── README.md
```

---

## 🎓 What I Learned / Neler Öğrendim

Bu projeyi geliştirirken İşletim Sistemleri dersindeki şu kavramları uyguladım:

- ✅ Thread Pool (İş Parçacığı Havuzu)
- ✅ Mutex & Semaphore (Senkronizasyon)
- ✅ SIMD Optimization (Donanım Optimizasyonu)
- ✅ Memory Management (Bellek Yönetimi)
- ✅ Native Interop (Diller Arası İletişim)
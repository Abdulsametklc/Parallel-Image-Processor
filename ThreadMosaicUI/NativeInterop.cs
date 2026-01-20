// NativeInterop.cs
// C++ DLL ile iletisim (P/Invoke)
//
// BU DOSYA NE YAPAR?
// C++ ile yazilmis ThreadMosaicEngine.dll dosyasiyla
// iletisim kurmak icin P/Invoke kullanir.
//
// MARSHAL NEDIR?
// Farkli bellek modellerine sahip diller arasi
// veri transferidir. C# managed, C++ unmanaged bellekle calisir.

using System;
using System.Runtime.InteropServices;

namespace ThreadMosaicUI
{
    /// <summary>
    /// Islem durumu bilgisi - her blok icin callback ile gelir
    /// </summary>
    public struct ProcessingStatusInfo
    {
        public int BlockId;
        public int ThreadId;
        public int CoreId;
        public bool IsProcessing;
        public double Progress;
        public long StartTime;
        public long EndTime;
    }
    
    /// <summary>
    /// Islem turu - C++ tarafindaki enum ile eslesir
    /// </summary>
    public enum ProcessingType
    {
        Brightness = 0,
        Contrast = 1,
        Grayscale = 2,
        GaussianBlur = 3,
        SobelEdge = 4
    }
    
    /// <summary>
    /// C++ DLL'e erisim saglayan statik sinif
    /// </summary>
    public static class NativeInterop
    {
        // DLL adi
        private const string DllName = "ThreadMosaicEngine.dll";
        
        // ===== CALLBACK DELEGESI =====
        // C++ tarafindan cagrilacak fonksiyon imzasi
        // UnmanagedFunctionPointer: C calling convention
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        public delegate void StatusCallback(
            int blockId,
            int threadId,
            int coreId,
            int isProcessing,
            double progress,
            long startTime,
            long endTime
        );
        
        // ===== MOTOR YONETIMI =====
        
        /// <summary>
        /// Yeni motor olustur
        /// </summary>
        /// <param name="threadCount">Thread sayisi (0 = otomatik)</param>
        /// <param name="blockSize">Blok boyutu (piksel)</param>
        /// <returns>Motor handle (IntPtr)</returns>
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern IntPtr Engine_Create(int threadCount, int blockSize);
        
        /// <summary>
        /// Motoru yok et
        /// </summary>
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Engine_Destroy(IntPtr engine);
        
        // ===== GORUNTU ISLEMLERI =====
        
        /// <summary>
        /// Goruntu isle
        /// </summary>
        /// <param name="engine">Motor handle</param>
        /// <param name="pixels">Piksel verisi (BGRA)</param>
        /// <param name="width">Goruntu genisligi</param>
        /// <param name="height">Goruntu yuksekligi</param>
        /// <param name="operationType">Islem turu (0-4)</param>
        /// <param name="value">Islem parametresi</param>
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Engine_ProcessImage(
            IntPtr engine,
            IntPtr pixels,
            int width,
            int height,
            int operationType,
            float value
        );
        
        /// <summary>
        /// Islemin bitmesini bekle
        /// </summary>
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Engine_WaitForCompletion(IntPtr engine);
        
        // ===== CALLBACK =====
        
        /// <summary>
        /// Durum callback'i ayarla
        /// </summary>
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Engine_SetStatusCallback(
            IntPtr engine,
            StatusCallback callback
        );
        
        // ===== ISTATISTIKLER =====
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Engine_GetTotalBlocks(IntPtr engine);
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Engine_GetProcessedBlocks(IntPtr engine);
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern double Engine_GetProgress(IntPtr engine);
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern long Engine_GetElapsedMs(IntPtr engine);
        
        // ===== SISTEM BILGISI =====
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int System_GetCoreCount();
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int System_HasSSE2();
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int System_HasAVX();
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int System_HasAVX2();
        
        [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int System_HasAVX512();
    }
    
    /// <summary>
    /// Motor sarmalayici - IDisposable ile otomatik temizlik
    /// </summary>
    public class ImageProcessorEngine : IDisposable
    {
        private IntPtr _engine;
        private bool _disposed;
        
        // Callback'i tutmak icin (GC'den koruma)
        private NativeInterop.StatusCallback? _callbackDelegate;
        
        // C# tarafinda kullanilacak event
        public event Action<ProcessingStatusInfo>? StatusUpdated;
        
        public ImageProcessorEngine(int threadCount = 0, int blockSize = 256)
        {
            _engine = NativeInterop.Engine_Create(threadCount, blockSize);
            
            if (_engine == IntPtr.Zero)
            {
                throw new InvalidOperationException("Motor olusturulamadi!");
            }
            
            // Callback'i ayarla
            _callbackDelegate = OnNativeCallback;
            NativeInterop.Engine_SetStatusCallback(_engine, _callbackDelegate);
        }
        
        private void OnNativeCallback(
            int blockId, int threadId, int coreId,
            int isProcessing, double progress,
            long startTime, long endTime)
        {
            var info = new ProcessingStatusInfo
            {
                BlockId = blockId,
                ThreadId = threadId,
                CoreId = coreId,
                IsProcessing = isProcessing != 0,
                Progress = progress,
                StartTime = startTime,
                EndTime = endTime
            };
            
            StatusUpdated?.Invoke(info);
        }
        
        /// <summary>
        /// Goruntu isle
        /// </summary>
        public void ProcessImage(IntPtr pixels, int width, int height, 
                                 ProcessingType type, float value)
        {
            if (_disposed) throw new ObjectDisposedException(nameof(ImageProcessorEngine));
            
            NativeInterop.Engine_ProcessImage(
                _engine, pixels, width, height,
                (int)type, value
            );
        }
        
        /// <summary>
        /// Islemin bitmesini bekle
        /// </summary>
        public void WaitForCompletion()
        {
            if (_disposed) return;
            NativeInterop.Engine_WaitForCompletion(_engine);
        }
        
        public int TotalBlocks => NativeInterop.Engine_GetTotalBlocks(_engine);
        public int ProcessedBlocks => NativeInterop.Engine_GetProcessedBlocks(_engine);
        public double Progress => NativeInterop.Engine_GetProgress(_engine);
        public long ElapsedMs => NativeInterop.Engine_GetElapsedMs(_engine);
        
        // Sistem bilgileri
        public static int CoreCount => NativeInterop.System_GetCoreCount();
        public static bool HasSSE2 => NativeInterop.System_HasSSE2() != 0;
        public static bool HasAVX => NativeInterop.System_HasAVX() != 0;
        public static bool HasAVX2 => NativeInterop.System_HasAVX2() != 0;
        public static bool HasAVX512 => NativeInterop.System_HasAVX512() != 0;
        
        public void Dispose()
        {
            if (!_disposed)
            {
                NativeInterop.Engine_Destroy(_engine);
                _engine = IntPtr.Zero;
                _disposed = true;
            }
        }
    }
}

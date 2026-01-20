// MainWindow.xaml.cs
// Ana pencere code-behind
//
// BU DOSYA NE YAPAR?
// - Kullanicidan goruntu alir
// - C++ DLL'i cagirarak goruntuyu isler (veya simulasyon modu)
// - Islem durumunu gercek zamanli gosterir

using System;
using System.Collections.Generic;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using Microsoft.Win32;

namespace ThreadMosaicUI
{
    public partial class MainWindow : Window
    {
        // Goruntu verileri
        private WriteableBitmap? _bitmap;
        private WriteableBitmap? _originalBitmap;
        private int _imageWidth;
        private int _imageHeight;
        
        // Islem motoru
        private ImageProcessorEngine? _engine;
        
        // Gorsellesme
        private ProcessingVisualizer? _visualizer;
        
        // UI guncelleme timer
        private System.Windows.Threading.DispatcherTimer? _updateTimer;
        
        // Simulasyon modu (DLL yoksa)
        private bool _simulationMode = false;
        private int _totalBlocks;
        private int _processedBlocks;
        private DateTime _startTime;
        
        public MainWindow()
        {
            InitializeComponent();
            
            Loaded += MainWindow_Loaded;
        }
        
        private void MainWindow_Loaded(object sender, RoutedEventArgs e)
        {
            // DLL kontrolu - yoksa simulasyon modu
            _simulationMode = !System.IO.File.Exists("ThreadMosaicEngine.dll");
            
            // Sistem bilgilerini goster
            UpdateSystemInfo();
            
            // CPU core renklerini olustur
            CreateCoreColorLegend();
            
            // Visualizer olustur
            _visualizer = new ProcessingVisualizer(ProcessingCanvas);
            
            if (_simulationMode)
            {
                StatusText.Text = "Simulation Mode (DLL not found)";
            }
        }
        
        private void CanvasContainer_SizeChanged(object sender, SizeChangedEventArgs e)
        {
            // Canvas boyutunu container'a esitle
            ProcessingCanvas.Width = e.NewSize.Width;
            ProcessingCanvas.Height = e.NewSize.Height;
            
            // Eger goruntu yuklenmisse grid'i yeniden olustur
            if (_bitmap != null && _visualizer != null)
            {
                int blockSize = GetSelectedBlockSize();
                _visualizer.CreateGrid(_imageWidth, _imageHeight, blockSize);
            }
        }
        
        private void UpdateSystemInfo()
        {
            int cores = Environment.ProcessorCount;
            string simd = "AVX2";
            
            if (!_simulationMode)
            {
                try
                {
                    cores = ImageProcessorEngine.CoreCount;
                    if (ImageProcessorEngine.HasAVX512) simd = "AVX-512";
                    else if (ImageProcessorEngine.HasAVX2) simd = "AVX2";
                    else if (ImageProcessorEngine.HasAVX) simd = "AVX";
                    else if (ImageProcessorEngine.HasSSE2) simd = "SSE2";
                }
                catch { /* DLL bulunamadi */ }
            }
            
            CpuCoresText.Text = $"{cores} Cores";
            SimdText.Text = simd + (_simulationMode ? " (Sim)" : "");
        }
        
        private void CreateCoreColorLegend()
        {
            int coreCount = Environment.ProcessorCount;
            Color[] colors = {
                Color.FromRgb(239, 68, 68),
                Color.FromRgb(249, 115, 22),
                Color.FromRgb(234, 179, 8),
                Color.FromRgb(34, 197, 94),
                Color.FromRgb(6, 182, 212),
                Color.FromRgb(59, 130, 246),
                Color.FromRgb(139, 92, 246),
                Color.FromRgb(236, 72, 153)
            };
            
            CoreColorsPanel.Items.Clear();
            
            for (int i = 0; i < System.Math.Min(coreCount, 8); i++)
            {
                var panel = new StackPanel
                {
                    Orientation = Orientation.Horizontal,
                    Margin = new Thickness(0, 0, 12, 8)
                };
                
                var rect = new Rectangle
                {
                    Width = 16,
                    Height = 16,
                    Fill = new SolidColorBrush(colors[i % colors.Length]),
                    RadiusX = 4,
                    RadiusY = 4,
                    Margin = new Thickness(0, 0, 6, 0)
                };
                
                var text = new TextBlock
                {
                    Text = $"Core {i}",
                    Foreground = (Brush)FindResource("TextSecondaryBrush"),
                    FontSize = 12,
                    VerticalAlignment = VerticalAlignment.Center
                };
                
                panel.Children.Add(rect);
                panel.Children.Add(text);
                CoreColorsPanel.Items.Add(panel);
            }
        }
        
        private void LoadImageButton_Click(object sender, RoutedEventArgs e)
        {
            var dialog = new OpenFileDialog
            {
                Filter = "Image Files|*.png;*.jpg;*.jpeg;*.bmp;*.tiff|All Files|*.*",
                Title = "Select an image"
            };
            
            if (dialog.ShowDialog() == true)
            {
                try
                {
                    LoadImage(dialog.FileName);
                }
                catch (Exception ex)
                {
                    MessageBox.Show($"Failed to load image: {ex.Message}", 
                                    "Error", MessageBoxButton.OK, MessageBoxImage.Error);
                }
            }
        }
        
        private void LoadImage(string path)
        {
            // Goruntuyu yukle
            var source = new BitmapImage(new Uri(path));
            
            // WriteableBitmap'e cevir (BGRA32 format)
            _bitmap = new WriteableBitmap(
                new FormatConvertedBitmap(source, PixelFormats.Bgra32, null, 0)
            );
            
            // Orijinali sakla (reset icin)
            _originalBitmap = _bitmap.Clone();
            
            _imageWidth = _bitmap.PixelWidth;
            _imageHeight = _bitmap.PixelHeight;
            
            // UI guncelle
            PreviewImage.Source = _bitmap;
            PlaceholderText.Visibility = Visibility.Collapsed;
            
            ResolutionText.Text = $"{_imageWidth} x {_imageHeight}";
            
            // Blok sayisini hesapla
            int blockSize = GetSelectedBlockSize();
            int cols = (_imageWidth + blockSize - 1) / blockSize;
            int rows = (_imageHeight + blockSize - 1) / blockSize;
            _totalBlocks = cols * rows;
            BlockCountText.Text = $"{_totalBlocks}";
            
            // Grid'i olustur
            if (_visualizer != null)
            {
                _visualizer.CreateGrid(_imageWidth, _imageHeight, blockSize);
            }
            
            // Butonlari aktif et
            ProcessButton.IsEnabled = true;
            ResetButton.IsEnabled = true;
            
            StatusText.Text = $"Loaded: {System.IO.Path.GetFileName(path)}";
        }
        
        private int GetSelectedBlockSize()
        {
            return BlockSizeCombo.SelectedIndex switch
            {
                0 => 128,
                1 => 256,
                2 => 512,
                _ => 256
            };
        }
        
        private int GetSelectedThreadCount()
        {
            return ThreadCountCombo.SelectedIndex switch
            {
                0 => 0, // Auto
                1 => 1,
                2 => 2,
                3 => 4,
                4 => 8,
                5 => 16,
                _ => 0
            };
        }
        
        private void ParameterSlider_ValueChanged(object sender, RoutedPropertyChangedEventArgs<double> e)
        {
            if (ParameterLabel != null)
            {
                ParameterLabel.Text = $"Value: {(int)ParameterSlider.Value}";
            }
        }
        
        private async void ProcessButton_Click(object sender, RoutedEventArgs e)
        {
            if (_bitmap == null) return;
            
            // UI'yi devre disi birak
            ProcessButton.IsEnabled = false;
            LoadImageButton.IsEnabled = false;
            
            // Grid'i sifirla
            _visualizer?.Reset();
            
            StatusText.Text = "Processing...";
            ProgressText.Text = "0%";
            ElapsedText.Text = "0 ms";
            _processedBlocks = 0;
            _startTime = DateTime.Now;
            
            try
            {
                if (_simulationMode)
                {
                    await ProcessImageSimulation();
                }
                else
                {
                    await ProcessImageNative();
                }
                
                StatusText.Text = "Processing complete!";
                ProgressText.Text = "100%";
            }
            catch (Exception ex)
            {
                StatusText.Text = $"Error: {ex.Message}";
            }
            finally
            {
                _engine?.Dispose();
                _engine = null;
                
                ProcessButton.IsEnabled = true;
                LoadImageButton.IsEnabled = true;
            }
        }
        
        // SIMULASYON MODU - DLL olmadan calisir
        private async Task ProcessImageSimulation()
        {
            if (_bitmap == null) return;
            
            int blockSize = GetSelectedBlockSize();
            int threadCount = GetSelectedThreadCount();
            if (threadCount == 0) threadCount = Environment.ProcessorCount;
            
            int cols = (_imageWidth + blockSize - 1) / blockSize;
            int sliderValue = (int)ParameterSlider.Value;
            
            var random = new Random();
            
            // Her blok icin sirayla islem yap (deadlock onleme)
            for (int blockId = 0; blockId < _totalBlocks; blockId++)
            {
                int coreId = random.Next(0, Environment.ProcessorCount);
                int threadId = blockId % threadCount;
                
                // Islem basladi - Grid guncelle
                var startStatus = new ProcessingStatusInfo
                {
                    BlockId = blockId,
                    ThreadId = threadId,
                    CoreId = coreId,
                    IsProcessing = true,
                    Progress = 0
                };
                _visualizer?.UpdateBlock(startStatus);
                
                // Kisa bekleyis (UI'nin guncellenmesi icin)
                await Task.Delay(2);
                
                // Goruntu blogu isle
                ApplyBrightnessToBlock(blockId, blockSize, cols, sliderValue);
                
                // Islem bitti - Grid guncelle
                var endStatus = new ProcessingStatusInfo
                {
                    BlockId = blockId,
                    ThreadId = threadId,
                    CoreId = coreId,
                    IsProcessing = false,
                    Progress = 1.0
                };
                _visualizer?.UpdateBlock(endStatus);
                
                _processedBlocks++;
                UpdateStatisticsSimulation();
                
                // UI guncellemesi icin bir frame bekle
                await Task.Delay(1);
            }
        }
        
        private void ApplyBrightnessToBlock(int blockId, int blockSize, int cols, int adjustment)
        {
            if (_bitmap == null) return;
            
            int blockX = (blockId % cols) * blockSize;
            int blockY = (blockId / cols) * blockSize;
            int blockW = System.Math.Min(blockSize, _imageWidth - blockX);
            int blockH = System.Math.Min(blockSize, _imageHeight - blockY);
            
            _bitmap.Lock();
            
            unsafe
            {
                byte* ptr = (byte*)_bitmap.BackBuffer;
                int stride = _bitmap.BackBufferStride;
                
                for (int y = blockY; y < blockY + blockH; y++)
                {
                    for (int x = blockX; x < blockX + blockW; x++)
                    {
                        int offset = y * stride + x * 4;
                        
                        // B, G, R kanallarini isle (A'yi atla)
                        for (int c = 0; c < 3; c++)
                        {
                            int val = ptr[offset + c] + adjustment;
                            ptr[offset + c] = (byte)System.Math.Clamp(val, 0, 255);
                        }
                    }
                }
            }
            
            _bitmap.AddDirtyRect(new Int32Rect(blockX, blockY, blockW, blockH));
            _bitmap.Unlock();
        }
        
        private void UpdateStatisticsSimulation()
        {
            double progress = (double)_processedBlocks / _totalBlocks * 100;
            ProgressText.Text = $"{progress:F0}%";
            ProgressBar.Value = progress;
            
            var elapsed = (DateTime.Now - _startTime).TotalMilliseconds;
            ElapsedText.Text = $"{elapsed:F0} ms";
            BlocksProcessedText.Text = $"{_processedBlocks} / {_totalBlocks}";
        }
        
        // NATIVE MOD - C++ DLL ile calisir
        private async Task ProcessImageNative()
        {
            if (_bitmap == null) return;
            
            int blockSize = GetSelectedBlockSize();
            int threadCount = GetSelectedThreadCount();
            
            _engine = new ImageProcessorEngine(threadCount, blockSize);
            _engine.StatusUpdated += OnProcessingStatusUpdated;
            
            _updateTimer = new System.Windows.Threading.DispatcherTimer
            {
                Interval = TimeSpan.FromMilliseconds(50)
            };
            _updateTimer.Tick += UpdateTimer_Tick;
            _updateTimer.Start();
            
            await Task.Run(() =>
            {
                _bitmap.Dispatcher.Invoke(() => _bitmap.Lock());
                
                try
                {
                    IntPtr buffer = IntPtr.Zero;
                    _bitmap.Dispatcher.Invoke(() => buffer = _bitmap.BackBuffer);
                    
                    var opType = (ProcessingType)OperationCombo.Dispatcher.Invoke(
                        () => OperationCombo.SelectedIndex
                    );
                    
                    float value = (float)ParameterSlider.Dispatcher.Invoke(
                        () => ParameterSlider.Value
                    );
                    
                    if (opType == ProcessingType.Contrast)
                    {
                        value = (value + 100) / 100;
                    }
                    
                    _engine!.ProcessImage(buffer, _imageWidth, _imageHeight, opType, value);
                    _engine.WaitForCompletion();
                }
                finally
                {
                    _bitmap.Dispatcher.Invoke(() =>
                    {
                        _bitmap.AddDirtyRect(new Int32Rect(0, 0, _imageWidth, _imageHeight));
                        _bitmap.Unlock();
                    });
                }
            });
            
            _updateTimer.Stop();
            UpdateStatistics();
        }
        
        private void OnProcessingStatusUpdated(ProcessingStatusInfo status)
        {
            Dispatcher.BeginInvoke(() =>
            {
                _visualizer?.UpdateBlock(status);
            });
        }
        
        private void UpdateTimer_Tick(object? sender, EventArgs e)
        {
            UpdateStatistics();
        }
        
        private void UpdateStatistics()
        {
            if (_engine == null) return;
            
            double progress = _engine.Progress * 100;
            ProgressText.Text = $"{progress:F0}%";
            ProgressBar.Value = progress;
            
            ElapsedText.Text = $"{_engine.ElapsedMs} ms";
            BlocksProcessedText.Text = $"{_engine.ProcessedBlocks} / {_engine.TotalBlocks}";
        }
        
        private void ResetButton_Click(object sender, RoutedEventArgs e)
        {
            if (_originalBitmap == null) return;
            
            _bitmap = _originalBitmap.Clone();
            PreviewImage.Source = _bitmap;
            
            _visualizer?.Reset();
            
            ProgressText.Text = "0%";
            ElapsedText.Text = "0 ms";
            BlocksProcessedText.Text = "0 / 0";
            ProgressBar.Value = 0;
            
            StatusText.Text = "Image reset";
        }
    }
}

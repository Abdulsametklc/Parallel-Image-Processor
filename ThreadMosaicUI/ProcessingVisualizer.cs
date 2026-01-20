// ProcessingVisualizer.cs
// Gercek zamanli gorsel islem izleyici
//
// BU SINIF NE YAPAR?
// Her goruntu blogunun hangi CPU cekirdeği tarafindan
// islendigini gercek zamanli olarak Canvas uzerinde gosterir.

using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Collections.Concurrent;

namespace ThreadMosaicUI
{
    /// <summary>
    /// Blok gorunumu bilgisi
    /// </summary>
    public class BlockVisual
    {
        public int BlockId { get; set; }
        public int Row { get; set; }
        public int Column { get; set; }
        public Rectangle? Rectangle { get; set; }
        public int LastCoreId { get; set; } = -1;
        public bool IsProcessing { get; set; }
    }
    
    /// <summary>
    /// Canvas uzerinde islem durumunu gosteren sinif
    /// </summary>
    public class ProcessingVisualizer
    {
        private readonly Canvas _canvas;
        private readonly ConcurrentDictionary<int, BlockVisual> _blocks;
        
        // CPU cekirdek renkleri
        private readonly Brush[] _coreColors;
        
        // Idle ve processing renkleri
        private readonly Brush _idleBrush;
        private readonly Brush _processingBorderBrush;
        
        // Grid boyutlari
        private int _columns;
        private int _rows;
        private double _cellWidth;
        private double _cellHeight;
        
        public ProcessingVisualizer(Canvas canvas)
        {
            _canvas = canvas;
            _blocks = new ConcurrentDictionary<int, BlockVisual>();
            
            // CPU cekirdek renkleri (8 renk)
            _coreColors = new Brush[]
            {
                new SolidColorBrush(Color.FromRgb(239, 68, 68)),   // Kirmizi
                new SolidColorBrush(Color.FromRgb(249, 115, 22)),  // Turuncu
                new SolidColorBrush(Color.FromRgb(234, 179, 8)),   // Sari
                new SolidColorBrush(Color.FromRgb(34, 197, 94)),   // Yesil
                new SolidColorBrush(Color.FromRgb(6, 182, 212)),   // Cyan
                new SolidColorBrush(Color.FromRgb(59, 130, 246)),  // Mavi
                new SolidColorBrush(Color.FromRgb(139, 92, 246)),  // Mor
                new SolidColorBrush(Color.FromRgb(236, 72, 153))   // Pembe
            };
            
            _idleBrush = new SolidColorBrush(Color.FromRgb(51, 65, 85));
            _processingBorderBrush = new SolidColorBrush(Colors.White);
        }
        
        /// <summary>
        /// Grid'i olustur
        /// </summary>
        public void CreateGrid(int imageWidth, int imageHeight, int blockSize)
        {
            _canvas.Children.Clear();
            _blocks.Clear();
            
            // Grid boyutlarini hesapla
            _columns = (imageWidth + blockSize - 1) / blockSize;
            _rows = (imageHeight + blockSize - 1) / blockSize;
            
            // Canvas boyutunu al (Width/Height veya ActualWidth/ActualHeight)
            double canvasWidth = double.IsNaN(_canvas.Width) ? _canvas.ActualWidth : _canvas.Width;
            double canvasHeight = double.IsNaN(_canvas.Height) ? _canvas.ActualHeight : _canvas.Height;
            
            // Boyut 0 ise cik
            if (canvasWidth <= 0 || canvasHeight <= 0)
            {
                return;
            }
            
            // Hucre boyutlarini hesapla
            _cellWidth = canvasWidth / _columns;
            _cellHeight = canvasHeight / _rows;
            
            // Her blok icin rectangle olustur
            int blockId = 0;
            for (int row = 0; row < _rows; row++)
            {
                for (int col = 0; col < _columns; col++)
                {
                    var rect = new Rectangle
                    {
                        Width = Math.Max(1, _cellWidth - 2),
                        Height = Math.Max(1, _cellHeight - 2),
                        Fill = _idleBrush,
                        Stroke = new SolidColorBrush(Color.FromRgb(71, 85, 105)),
                        StrokeThickness = 1,
                        RadiusX = 2,
                        RadiusY = 2
                    };
                    
                    Canvas.SetLeft(rect, col * _cellWidth + 1);
                    Canvas.SetTop(rect, row * _cellHeight + 1);
                    
                    _canvas.Children.Add(rect);
                    
                    var visual = new BlockVisual
                    {
                        BlockId = blockId,
                        Row = row,
                        Column = col,
                        Rectangle = rect
                    };
                    
                    _blocks[blockId] = visual;
                    blockId++;
                }
            }
        }
        
        /// <summary>
        /// Blok durumunu guncelle
        /// </summary>
        public void UpdateBlock(ProcessingStatusInfo status)
        {
            if (!_blocks.TryGetValue(status.BlockId, out var visual) || 
                visual.Rectangle == null)
            {
                return;
            }
            
            var rect = visual.Rectangle;
            
            if (status.IsProcessing)
            {
                // Isleniyor: Core rengini kullan
                int colorIndex = status.CoreId % _coreColors.Length;
                rect.Fill = _coreColors[colorIndex];
                rect.Stroke = _processingBorderBrush;
                rect.StrokeThickness = 2;
                visual.IsProcessing = true;
                visual.LastCoreId = status.CoreId;
            }
            else
            {
                // Tamamlandi: Soluk core rengi
                int colorIndex = status.CoreId % _coreColors.Length;
                var color = ((SolidColorBrush)_coreColors[colorIndex]).Color;
                rect.Fill = new SolidColorBrush(Color.FromArgb(128, color.R, color.G, color.B));
                rect.Stroke = new SolidColorBrush(Color.FromRgb(71, 85, 105));
                rect.StrokeThickness = 1;
                visual.IsProcessing = false;
            }
        }
        
        /// <summary>
        /// Grid'i sifirla
        /// </summary>
        public void Reset()
        {
            foreach (var visual in _blocks.Values)
            {
                if (visual.Rectangle != null)
                {
                    visual.Rectangle.Fill = _idleBrush;
                    visual.Rectangle.Stroke = new SolidColorBrush(Color.FromRgb(71, 85, 105));
                    visual.Rectangle.StrokeThickness = 1;
                    visual.IsProcessing = false;
                    visual.LastCoreId = -1;
                }
            }
        }
        
        /// <summary>
        /// CPU core rengini al
        /// </summary>
        public Brush GetCoreColor(int coreId)
        {
            return _coreColors[coreId % _coreColors.Length];
        }
        
        public int TotalBlocks => _blocks.Count;
        public int Columns => _columns;
        public int Rows => _rows;
    }
}

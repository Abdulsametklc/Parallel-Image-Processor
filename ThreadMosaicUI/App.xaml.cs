using System.Windows;

namespace ThreadMosaicUI
{
    /// <summary>
    /// App.xaml.cs - Uygulama giris noktasi
    /// </summary>
    public partial class App : Application
    {
        protected override void OnStartup(StartupEventArgs e)
        {
            base.OnStartup(e);
            
            // Global exception handler
            DispatcherUnhandledException += (sender, args) =>
            {
                MessageBox.Show(
                    $"Beklenmeyen hata: {args.Exception.Message}",
                    "Hata",
                    MessageBoxButton.OK,
                    MessageBoxImage.Error
                );
                args.Handled = true;
            };
        }
    }
}

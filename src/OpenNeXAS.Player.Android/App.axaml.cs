using Avalonia.Controls.ApplicationLifetimes;
using Avalonia.Markup.Xaml;
using Avalonia.Threading;
using OpenNeXAS.Player.UI;
using OpenNeXAS.Player.Views;

namespace OpenNeXAS.Player.Android;

public partial class App : Avalonia.Application
{
    private static MainView? s_view;
    private static bool s_initStarted;

    public override void Initialize()
    {
        PlayerUiSettings.SingleGameMode = true;
        PlayerData.OpenFolder = AndroidStorage.OpenFolder;
        AndroidStorage.Initialize(global::Android.App.Application.Context);
        DebugLog.InstallGlobalHandlers();
        AvaloniaXamlLoader.Load(this);
        var settings = PlayerUiSettings.Load();
        UiStrings.Apply(settings.Language);
        Styles.Add(PlayerTheme.Fluent());
        PlayerTheme.Apply(this, settings.Theme);
    }

    public override void OnFrameworkInitializationCompleted()
    {
        if (ApplicationLifetime is ISingleViewApplicationLifetime singleView)
        {
            var view = s_view = new MainView();
            PlayerUiSettings.RequestDataPackImport = () =>
                BundledGameExtractor.PromptForZip(global::Android.App.Application.Context, view, mandatory: false);
            singleView.MainView = view;
            view.AttachedToVisualTree += (_, _) =>
            {
                if (s_initStarted) return;
                s_initStarted = true;
                Dispatcher.UIThread.Post(() =>
                    _ = BundledGameExtractor.EnsureAndRegisterAsync(global::Android.App.Application.Context, view));
            };
        }
        base.OnFrameworkInitializationCompleted();
    }

    public static void OnResumed()
    {
        // Storage lives in app-private external files dir; no permission re-scan needed.
    }
}

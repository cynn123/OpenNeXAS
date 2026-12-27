using System.Runtime.InteropServices;
using Android.App;
using Android.Content.PM;
using Android.OS;
using Android.Views;
using Avalonia;
using Avalonia.Android;
using OpenNeXAS.Player.Views;

namespace OpenNeXAS.Player.Android;

[Activity(
    Label = "青空下的约定",
    Theme = "@style/MyTheme.NoActionBar",
    Icon = "@mipmap/icon",
    MainLauncher = true,
    LaunchMode = LaunchMode.SingleTask,
    ScreenOrientation = ScreenOrientation.SensorLandscape,
    ConfigurationChanges = ConfigChanges.Orientation | ConfigChanges.ScreenSize | ConfigChanges.SmallestScreenSize |
        ConfigChanges.ScreenLayout | ConfigChanges.UiMode | ConfigChanges.Keyboard | ConfigChanges.KeyboardHidden |
        ConfigChanges.Navigation | ConfigChanges.Density)]
public class MainActivity : AvaloniaMainActivity<App>
{
    public static MainActivity? Current { get; private set; }

    private static bool s_resolverInstalled;

    private static void InstallLibAndroidResolver()
    {
        if (s_resolverInstalled) return;
        s_resolverInstalled = true;
        if (!NativeLibrary.TryLoad("libandroid.so", out var libAndroid) &&
            !NativeLibrary.TryLoad("/system/lib64/libandroid.so", out libAndroid))
            return;
        try
        {
            NativeLibrary.SetDllImportResolver(typeof(AvaloniaMainActivity).Assembly, (name, _, _) =>
                name is "android" or "libandroid.so" ? libAndroid : IntPtr.Zero);
        }
        catch { }
    }

    protected override void OnCreate(Bundle? savedInstanceState)
    {
        Current = this;
        InstallLibAndroidResolver();
        MainView.AudioOutputFactory = audio => new AndroidAudioOutput(audio);
        base.OnCreate(savedInstanceState);

        if (OperatingSystem.IsAndroidVersionAtLeast(28) && Window?.Attributes is { } attrs)
            attrs.LayoutInDisplayCutoutMode = OperatingSystem.IsAndroidVersionAtLeast(30)
                ? LayoutInDisplayCutoutMode.Always
                : LayoutInDisplayCutoutMode.ShortEdges;

        VolumeControlStream = global::Android.Media.Stream.Music;
        HideSystemBars();
    }

    protected override void OnResume()
    {
        Current = this;
        base.OnResume();
        HideSystemBars();
        App.OnResumed();
        MainView.SetAppActive(true);
    }

    protected override void OnPause()
    {
        MainView.SetAppActive(false);
        base.OnPause();
    }

    public override void OnWindowFocusChanged(bool hasFocus)
    {
        base.OnWindowFocusChanged(hasFocus);
        if (hasFocus) HideSystemBars();
    }

    private void HideSystemBars()
    {
        var window = Window;
        if (window == null) return;
        if (OperatingSystem.IsAndroidVersionAtLeast(30))
        {
#pragma warning disable CA1422
            window.SetDecorFitsSystemWindows(false);
#pragma warning restore CA1422
            if (window.InsetsController is { } controller)
            {
                controller.SystemBarsBehavior = (int)WindowInsetsControllerBehavior.ShowTransientBarsBySwipe;
                controller.Hide(WindowInsets.Type.SystemBars());
            }
        }
        else if (window.DecorView is { } decor)
        {
#pragma warning disable CA1422, CS0618
            decor.SystemUiVisibility = (StatusBarVisibility)(
                SystemUiFlags.ImmersiveSticky |
                SystemUiFlags.LayoutStable |
                SystemUiFlags.LayoutHideNavigation |
                SystemUiFlags.LayoutFullscreen |
                SystemUiFlags.HideNavigation |
                SystemUiFlags.Fullscreen);
#pragma warning restore CA1422, CS0618
        }
    }

    protected override AppBuilder CustomizeAppBuilder(AppBuilder builder)
    {
        return base.CustomizeAppBuilder(builder)
            .WithInterFont();
    }
}

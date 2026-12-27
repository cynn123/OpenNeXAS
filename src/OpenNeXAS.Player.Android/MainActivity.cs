using System.Runtime.InteropServices;
using Android.App;
using Android.Content;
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
    private const int PickZipRequestCode = 4091;
    private Action<global::Android.Net.Uri?>? _zipPickCallback;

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

    public void PickZipFile(Action<global::Android.Net.Uri?> callback)
    {
        _zipPickCallback = callback;
        var intent = new Intent(Intent.ActionOpenDocument);
        intent.AddCategory(Intent.CategoryOpenable);
        intent.SetType("*/*");
        intent.PutExtra(Intent.ExtraMimeTypes, new[] { "application/zip", "application/x-zip-compressed", "application/octet-stream", "*/*" });
#pragma warning disable CA1422
        StartActivityForResult(intent, PickZipRequestCode);
#pragma warning restore CA1422
    }

    public void SetKeepScreenOn(bool on)
    {
        RunOnUiThread(() =>
        {
            if (on) Window?.AddFlags(WindowManagerFlags.KeepScreenOn);
            else Window?.ClearFlags(WindowManagerFlags.KeepScreenOn);
        });
    }

#pragma warning disable CA1422
    protected override void OnActivityResult(int requestCode, Result resultCode, Intent? data)
    {
        if (requestCode == PickZipRequestCode)
        {
            var cb = _zipPickCallback;
            _zipPickCallback = null;
            cb?.Invoke(resultCode == Result.Ok ? data?.Data : null);
            return;
        }
        base.OnActivityResult(requestCode, resultCode, data);
    }
#pragma warning restore CA1422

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

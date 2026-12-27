// App-private external storage for standalone Kono Aozora ni Yakusoku o APK:
// game data and saves live in /sdcard/Android/data/com.aozora.opennexas/files/, requiring no runtime
// storage permissions on Android 7..16 while remaining accessible over USB for save backups.

using Android.Content;
using Android.Provider;
using OpenNeXAS.Player.UI;
using AndroidEnvironment = Android.OS.Environment;

namespace OpenNeXAS.Player.Android;

public static class AndroidStorage
{
    private static string Shared => AndroidEnvironment.ExternalStorageDirectory?.AbsolutePath ?? "/storage/emulated/0";

    public static string AppRoot(Context context) =>
        context.GetExternalFilesDir(null)?.AbsolutePath
        ?? context.FilesDir?.AbsolutePath
        ?? Path.Combine(Shared, "Android/data/com.aozora.opennexas/files");

    public static string GameDir(Context context) => Path.Combine(AppRoot(context), "game");

    public static string SavesDir(Context context) => Path.Combine(AppRoot(context), "Saves");

    public static void Initialize(Context context)
    {
        string saves = SavesDir(context);
        Directory.CreateDirectory(saves);
        PlayerData.Root = saves;
    }

    public static bool OpenFolder(string path)
    {
        string full = Path.GetFullPath(path);
        if (MainActivity.Current is not { } activity || !full.StartsWith(Shared + "/", StringComparison.Ordinal))
            return false;
        try
        {
            var uri = DocumentsContract.BuildDocumentUri("com.android.externalstorage.documents", "primary:" + full[(Shared.Length + 1)..]);
            var intent = new Intent(Intent.ActionView);
            intent.SetDataAndType(uri, DocumentsContract.Document.MimeTypeDir);
            intent.AddFlags(ActivityFlags.NewTask);
            activity.StartActivity(intent);
            return true;
        }
        catch (Exception e) when (e is ActivityNotFoundException or Java.Lang.Exception)
        {
            return false;
        }
    }
}

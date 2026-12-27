// In-app ZIP data pack importer for Kono Aozora ni Yakusoku o.
// Uses Android SAF (ACTION_OPEN_DOCUMENT) so zero storage permissions are needed on Android 7..16,
// opens a 64-bit seekable FileStream via ParcelFileDescriptor (supporting >2 GiB ZIP32/ZIP64 packs
// with zero temp copy and accurate MB/% progress), with sequential ZipInputStream fallback.

using System.IO.Compression;
using System.Text;
using Android.Content;
using Avalonia.Threading;
using Microsoft.Win32.SafeHandles;
using OpenNeXAS.Player.UI;
using OpenNeXAS.Player.Views;

namespace OpenNeXAS.Player.Android;

public static class BundledGameExtractor
{
    private const string ReadyMarker = ".aozora_ready_v2";
    private static bool s_importing;

    public static bool IsGameReady(Context context)
    {
        string dir = AndroidStorage.GameDir(context);
        if (!Directory.Exists(dir)) return false;
        bool hasScript = Directory.EnumerateFiles(dir, "*.pac")
            .Any(f => string.Equals(Path.GetFileName(f), "script.pac", StringComparison.OrdinalIgnoreCase));
        bool hasPatch = Directory.EnumerateFiles(dir, "*.pac")
            .Any(f => string.Equals(Path.GetFileName(f), "ck-gal2.pac", StringComparison.OrdinalIgnoreCase));
        return hasScript && hasPatch && File.Exists(Path.Combine(dir, ReadyMarker));
    }

    public static async Task EnsureAndRegisterAsync(Context context, MainView view)
    {
        if (IsGameReady(context))
        {
            await RegisterGameAsync(context, view);
            return;
        }
        PromptForZip(context, view, mandatory: true);
    }

    public static void PromptForZip(Context context, MainView view, bool mandatory)
    {
        if (s_importing) return;
        Dispatcher.UIThread.Post(() =>
        {
            if (mandatory)
            {
                view.ShowInitPrompt(UiStrings.InitNeedPack, UiStrings.InitSelectZip, () => LaunchPicker(context, view, mandatory: true));
            }
            else
            {
                LaunchPicker(context, view, mandatory: false);
            }
        });
    }

    private static void LaunchPicker(Context context, MainView view, bool mandatory)
    {
        var activity = MainActivity.Current;
        if (activity == null) return;
        activity.PickZipFile(uri =>
        {
            if (uri == null)
            {
                if (mandatory)
                    Dispatcher.UIThread.Post(() =>
                        view.ShowInitPrompt(UiStrings.InitNeedPack, UiStrings.InitSelectZip, () => LaunchPicker(context, view, mandatory: true)));
                return;
            }
            _ = ImportZipUriAsync(context, view, uri, mandatory);
        });
    }

    private static async Task ImportZipUriAsync(Context context, MainView view, global::Android.Net.Uri uri, bool mandatory)
    {
        if (s_importing) return;
        s_importing = true;
        MainActivity.Current?.SetKeepScreenOn(true);
        string targetDir = AndroidStorage.GameDir(context);

        await Dispatcher.UIThread.InvokeAsync(() =>
            view.ShowInitProgress(UiStrings.InitPreparing, -1, ""));

        try
        {
            await Task.Run(() => ExtractFromUri(context, view, uri, targetDir));

            // Validate extracted game files
            bool hasScript = Directory.EnumerateFiles(targetDir, "*.pac")
                .Any(f => string.Equals(Path.GetFileName(f), "script.pac", StringComparison.OrdinalIgnoreCase));
            bool hasPatch = Directory.EnumerateFiles(targetDir, "*.pac")
                .Any(f => string.Equals(Path.GetFileName(f), "ck-gal2.pac", StringComparison.OrdinalIgnoreCase));
            if (!hasScript || !hasPatch)
                throw new InvalidDataException(UiStrings.InitInvalidPack);

            File.WriteAllText(Path.Combine(targetDir, ReadyMarker), "ok");
            await RegisterGameAsync(context, view);
            await Dispatcher.UIThread.InvokeAsync(view.HideInitProgress);
        }
        catch (Exception ex)
        {
            await Dispatcher.UIThread.InvokeAsync(() =>
                view.ShowInitError(ex.Message, () => LaunchPicker(context, view, mandatory)));
        }
        finally
        {
            MainActivity.Current?.SetKeepScreenOn(false);
            s_importing = false;
        }
    }

    private static async Task RegisterGameAsync(Context context, MainView view)
    {
        string gameDir = AndroidStorage.GameDir(context);
        await Task.Run(() => GameLibrary.SetSingleGame(gameDir, UiStrings.AppTitle));
        await Dispatcher.UIThread.InvokeAsync(() => view.RefreshLibrary(gameDir));
    }

    private static void ExtractFromUri(Context context, MainView view, global::Android.Net.Uri uri, string targetDir)
    {
        Directory.CreateDirectory(targetDir);
        string readyFile = Path.Combine(targetDir, ReadyMarker);
        if (File.Exists(readyFile)) File.Delete(readyFile);

        var resolver = context.ContentResolver ?? throw new InvalidOperationException("ContentResolver unavailable");

        // Primary path: seekable 64-bit FileStream over ParcelFileDescriptor (zero temp copy, exact MB/% progress)
        using var pfd = resolver.OpenFileDescriptor(uri, "r");
        if (pfd != null)
        {
            using var handle = new SafeFileHandle((nint)pfd.Fd, ownsHandle: false);
            using var fs = new FileStream(handle, FileAccess.Read, 1024 * 1024);
            if (fs.CanSeek && fs.Length > 0)
            {
                ExtractWithZipArchive(fs, targetDir, view);
                return;
            }
        }

        // Fallback path: sequential ZipInputStream for non-seekable virtual SAF providers
        long? approxTotal = null;
        try
        {
            using var afd = resolver.OpenAssetFileDescriptor(uri, "r");
            if (afd != null && afd.Length > 0) approxTotal = afd.Length;
        }
        catch { }
        using var rawStream = resolver.OpenInputStream(uri) ?? throw new IOException("Cannot open selected ZIP file");
        ExtractSequential(rawStream, approxTotal, targetDir, view);
    }

    private static void ExtractWithZipArchive(Stream stream, string targetDir, MainView view)
    {
        using var archive = new ZipArchive(stream, ZipArchiveMode.Read, leaveOpen: true, entryNameEncoding: Encoding.UTF8);
        var files = archive.Entries.Where(e => !string.IsNullOrEmpty(e.Name)).ToList();
        if (files.Count == 0) throw new InvalidDataException(UiStrings.InitInvalidPack);

        string stripPrefix = DetectRootPrefix(files.Select(e => e.FullName));
        long totalBytes = files.Sum(e => Math.Max(0L, e.Length));
        long doneBytes = 0;
        long lastTick = 0;
        byte[] buffer = new byte[1024 * 1024];

        foreach (var entry in files)
        {
            string? rel = NormalizeRelPath(entry.FullName, stripPrefix);
            if (rel == null) continue;

            string destPath = Path.Combine(targetDir, rel.Replace('/', Path.DirectorySeparatorChar));
            string? parent = Path.GetDirectoryName(destPath);
            if (!string.IsNullOrEmpty(parent)) Directory.CreateDirectory(parent);

            string tmpPath = destPath + ".part";
            using (var src = entry.Open())
            using (var dst = new FileStream(tmpPath, FileMode.Create, FileAccess.Write, FileShare.None, buffer.Length))
            {
                int read;
                while ((read = src.Read(buffer, 0, buffer.Length)) > 0)
                {
                    dst.Write(buffer, 0, read);
                    doneBytes += read;
                    ReportProgress(view, rel, doneBytes, totalBytes, force: false, ref lastTick);
                }
            }
            if (File.Exists(destPath)) File.Delete(destPath);
            File.Move(tmpPath, destPath);
            ReportProgress(view, rel, doneBytes, totalBytes, force: true, ref lastTick);
        }
    }

    private static void ExtractSequential(Stream input, long? approxTotal, string targetDir, MainView view)
    {
        using var zis = new Java.Util.Zip.ZipInputStream(input, Java.Nio.Charset.Charset.ForName("UTF-8")!);
        byte[] buffer = new byte[1024 * 1024];
        long doneBytes = 0;
        long lastTick = 0;
        string? stripPrefix = null;

        Java.Util.Zip.ZipEntry? entry;
        while ((entry = zis.NextEntry) != null)
        {
            if (entry.IsDirectory) { zis.CloseEntry(); continue; }
            string full = (entry.Name ?? "").Replace('\\', '/').TrimStart('/');
            if (stripPrefix == null)
            {
                int slash = full.IndexOf('/');
                if (slash > 0 && !full.StartsWith("Movie/", StringComparison.OrdinalIgnoreCase))
                    stripPrefix = full[..(slash + 1)];
                else
                    stripPrefix = "";
            }
            string? rel = NormalizeRelPath(full, stripPrefix);
            if (rel == null) { zis.CloseEntry(); continue; }

            string destPath = Path.Combine(targetDir, rel.Replace('/', Path.DirectorySeparatorChar));
            string? parent = Path.GetDirectoryName(destPath);
            if (!string.IsNullOrEmpty(parent)) Directory.CreateDirectory(parent);

            string tmpPath = destPath + ".part";
            using (var dst = new FileStream(tmpPath, FileMode.Create, FileAccess.Write, FileShare.None, buffer.Length))
            {
                int read;
                while ((read = zis.Read(buffer, 0, buffer.Length)) > 0)
                {
                    dst.Write(buffer, 0, read);
                    doneBytes += read;
                    ReportProgress(view, rel, doneBytes, approxTotal ?? 0, force: false, ref lastTick);
                }
            }
            if (File.Exists(destPath)) File.Delete(destPath);
            File.Move(tmpPath, destPath);
            ReportProgress(view, rel, doneBytes, approxTotal ?? 0, force: true, ref lastTick);
            zis.CloseEntry();
        }
    }

    private static string DetectRootPrefix(IEnumerable<string> fullNames)
    {
        string? common = null;
        foreach (string raw in fullNames)
        {
            string norm = raw.Replace('\\', '/').TrimStart('/');
            int slash = norm.IndexOf('/');
            if (slash <= 0) return "";
            string first = norm[..(slash + 1)];
            if (first.Equals("Movie/", StringComparison.OrdinalIgnoreCase)) return "";
            if (common == null) common = first;
            else if (!string.Equals(common, first, StringComparison.OrdinalIgnoreCase)) return "";
        }
        return common ?? "";
    }

    private static string? NormalizeRelPath(string raw, string stripPrefix)
    {
        string norm = raw.Replace('\\', '/').TrimStart('/');
        if (stripPrefix.Length > 0 && norm.StartsWith(stripPrefix, StringComparison.OrdinalIgnoreCase))
            norm = norm[stripPrefix.Length..];
        if (string.IsNullOrWhiteSpace(norm) || norm.EndsWith('/')) return null;
        var parts = norm.Split('/', StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length == 0 || parts.Any(p => p is "." or "..")) return null;
        return string.Join('/', parts);
    }

    private static string FormatMb(long bytes) => $"{bytes / 1048576.0:F0} MB";

    private static void ReportProgress(MainView view, string rel, long done, long total, bool force, ref long lastTick)
    {
        long now = Environment.TickCount64;
        if (!force && now - lastTick < 150) return;
        lastTick = now;
        double ratio = total > 0 ? Math.Clamp((double)done / total, 0.0, 1.0) : -1.0;
        string totalStr = total > 0 ? FormatMb(total) : "...";
        string detail = string.Format(UiStrings.InitFileProgress, Path.GetFileName(rel), FormatMb(done), totalStr);
        Dispatcher.UIThread.Post(() => view.ShowInitProgress(UiStrings.InitPreparing, ratio, detail));
    }
}

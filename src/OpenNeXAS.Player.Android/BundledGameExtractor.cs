// First-launch extractor for game assets embedded inside APK assets/game/.
// Streams files with a 1 MiB buffer (resumable per file by exact byte size) so even the 802 MiB
// Voice.pac unpacks cleanly with minimal memory footprint and accurate progress reporting.

using Android.Content;
using Avalonia.Threading;
using OpenNeXAS.Player.UI;
using OpenNeXAS.Player.Views;

namespace OpenNeXAS.Player.Android;

public static class BundledGameExtractor
{
    private const string AssetRoot = "game";
    private const string ManifestName = "manifest.txt";
    private const string ReadyMarker = ".aozora_ready_v1";

    private sealed record ManifestItem(string RelativePath, long Size);

    private static List<ManifestItem> ReadManifest(Context context)
    {
        var items = new List<ManifestItem>();
        var assets = context.Assets ?? throw new InvalidOperationException("Android AssetManager unavailable");
        try
        {
            using var stream = assets.Open($"{AssetRoot}/{ManifestName}");
            using var reader = new StreamReader(stream);
            while (reader.ReadLine() is { } line)
            {
                string trimmed = line.Trim();
                if (trimmed.Length == 0 || trimmed.StartsWith('#')) continue;
                int sep = trimmed.IndexOf('|');
                if (sep <= 0) continue;
                string rel = trimmed[..sep].Replace('\\', '/');
                long size = long.TryParse(trimmed[(sep + 1)..], out long s) ? s : 0;
                items.Add(new ManifestItem(rel, size));
            }
        }
        catch (Java.IO.FileNotFoundException)
        {
            // No manifest present (e.g., shell APK before asset injection)
        }
        return items;
    }

    private static bool IsReady(string targetDir, List<ManifestItem> items)
    {
        if (items.Count == 0) return false;
        if (!File.Exists(Path.Combine(targetDir, ReadyMarker))) return false;
        foreach (var item in items)
        {
            string full = Path.Combine(targetDir, item.RelativePath.Replace('/', Path.DirectorySeparatorChar));
            var info = new FileInfo(full);
            if (!info.Exists || (item.Size > 0 && info.Length != item.Size))
                return false;
        }
        return true;
    }

    private static string FormatMb(long bytes) => $"{bytes / 1048576.0:F0} MB";

    public static async Task<bool> EnsureExtractedAsync(Context context, MainView view)
    {
        string targetDir = AndroidStorage.GameDir(context);
        var items = ReadManifest(context);
        if (items.Count == 0)
        {
            // Fallback: if files were placed manually in targetDir, still allow launching.
            if (Directory.Exists(targetDir) && Directory.EnumerateFiles(targetDir, "*.pac").Any())
                return true;
            await Dispatcher.UIThread.InvokeAsync(() =>
                view.ShowInitError(UiStrings.InitMissingAssets, () => _ = EnsureAndRegisterAsync(context, view)));
            return false;
        }

        if (IsReady(targetDir, items))
            return true;

        long totalBytes = items.Sum(x => Math.Max(0, x.Size));
        await Dispatcher.UIThread.InvokeAsync(() =>
            view.ShowInitProgress(UiStrings.InitPreparing, 0, $"0 MB / {FormatMb(totalBytes)}"));

        try
        {
            await Task.Run(() =>
            {
                Directory.CreateDirectory(targetDir);
                var assets = context.Assets!;
                byte[] buffer = new byte[1024 * 1024]; // 1 MiB streaming buffer
                long doneBytes = 0;
                long lastReportTick = 0;

                foreach (var item in items)
                {
                    string relOs = item.RelativePath.Replace('/', Path.DirectorySeparatorChar);
                    string destPath = Path.Combine(targetDir, relOs);
                    string? parent = Path.GetDirectoryName(destPath);
                    if (!string.IsNullOrEmpty(parent)) Directory.CreateDirectory(parent);

                    // Skip already-extracted complete files (resumable if interrupted)
                    var existing = new FileInfo(destPath);
                    if (existing.Exists && item.Size > 0 && existing.Length == item.Size)
                    {
                        doneBytes += item.Size;
                        ReportProgress(view, item.RelativePath, doneBytes, totalBytes, force: true, ref lastReportTick);
                        continue;
                    }

                    string tmpPath = destPath + ".part";
                    using (var src = assets.Open($"{AssetRoot}/{item.RelativePath}"))
                    using (var dst = new FileStream(tmpPath, FileMode.Create, FileAccess.Write, FileShare.None, buffer.Length))
                    {
                        int read;
                        while ((read = src.Read(buffer, 0, buffer.Length)) > 0)
                        {
                            dst.Write(buffer, 0, read);
                            doneBytes += read;
                            ReportProgress(view, item.RelativePath, doneBytes, totalBytes, force: false, ref lastReportTick);
                        }
                    }

                    if (File.Exists(destPath)) File.Delete(destPath);
                    File.Move(tmpPath, destPath);
                    ReportProgress(view, item.RelativePath, doneBytes, totalBytes, force: true, ref lastReportTick);
                }

                File.WriteAllText(Path.Combine(targetDir, ReadyMarker), "ok");
            });

            await Dispatcher.UIThread.InvokeAsync(view.HideInitProgress);
            return true;
        }
        catch (Exception ex)
        {
            await Dispatcher.UIThread.InvokeAsync(() =>
                view.ShowInitError(ex.Message, () => _ = EnsureAndRegisterAsync(context, view)));
            return false;
        }
    }

    public static async Task EnsureAndRegisterAsync(Context context, MainView view)
    {
        bool ok = await EnsureExtractedAsync(context, view);
        if (!ok) return;
        string gameDir = AndroidStorage.GameDir(context);
        await Task.Run(() => GameLibrary.SetSingleGame(gameDir, UiStrings.AppTitle));
        await Dispatcher.UIThread.InvokeAsync(() => view.RefreshLibrary(gameDir));
    }

    private static void ReportProgress(MainView view, string name, long done, long total, bool force, ref long lastTick)
    {
        long now = Environment.TickCount64;
        if (!force && now - lastTick < 150) return;
        lastTick = now;
        double ratio = total > 0 ? Math.Clamp((double)done / total, 0.0, 1.0) : 0.0;
        string detail = string.Format(UiStrings.InitFileProgress, Path.GetFileName(name), FormatMb(done), FormatMb(total));
        Dispatcher.UIThread.Post(() => view.ShowInitProgress(UiStrings.InitPreparing, ratio, detail));
    }
}

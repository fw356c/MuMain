namespace MuLauncher.Core;

/// <summary>Brings a list of the client's files up to date: finds the missing or changed ones and downloads them.</summary>
internal static class ClientFiles
{
    /// <summary>Returns how many files it downloaded. `cacheFile` names the hash cache in the work folder; every list needs its own, as saving keeps only its files.</summary>
    public static async Task<int> UpdateAsync(string root, string cacheFile, IReadOnlyList<ManifestEntry> files, UpdateDownloader downloader, UpdateProgress progress, Action<UpdatePhase> onPhase, CancellationToken cancellation)
    {
        var cache = HashCache.Load(Path.Combine(root, ProtectedFiles.WorkFolder, cacheFile));
        var scanner = new FileScanner(root, cache);
        try
        {
            onPhase(UpdatePhase.Scanning);
            progress.Start(files.Count, 0);
            var outdated = await Task.Run(() => scanner.FindOutdated(files, path =>
            {
                progress.SetCurrentFile(path);
                progress.FileDone();
            }, cancellation), cancellation).ConfigureAwait(false);

            onPhase(UpdatePhase.Downloading);
            await downloader.DownloadAllAsync(outdated, scanner.Remember, cancellation).ConfigureAwait(false);
            return outdated.Count;
        }
        finally
        {
            cache.Save();
        }
    }
}

namespace MuLauncher.Core;

/// <summary>
/// One update of the client folder: the signed manifest, the launcher itself, then every missing or changed file.
/// Any failure throws an <see cref="UpdateException"/>, and the game must not be started.
/// </summary>
public sealed class UpdateSession
{
    private const string HashCacheFile = "hashes.json";

    private readonly HttpClient _http;
    private readonly Uri _channelUrl;
    private readonly UpdateSignatureVerifier _verifier;
    private readonly string _root;
    private readonly string _exePath;
    private readonly UpdateDownloader _downloader;
    private volatile UpdatePhase _phase;

    public UpdateSession(HttpClient http, Uri channelUrl, UpdateSignatureVerifier verifier, string root, string exePath, UpdateProgress progress)
    {
        _http = http;
        _channelUrl = channelUrl;
        _verifier = verifier;
        _root = root;
        _exePath = exePath;
        Progress = progress;
        _downloader = new UpdateDownloader(http, channelUrl, root, progress);
    }

    public UpdatePhase Phase => _phase;

    public UpdateProgress Progress { get; }

    /// <summary>`afterSelfUpdate`: this launcher was just put in place, so a launcher that still differs is an error.</summary>
    public async Task<UpdateResult> RunAsync(bool afterSelfUpdate, CancellationToken cancellation)
    {
        _phase = UpdatePhase.FetchingManifest;
        var manifest = await UpdateChannel.FetchManifestAsync(_http, _channelUrl, _verifier, cancellation).ConfigureAwait(false);

        if (manifest.Launcher is { } launcher && SelfUpdate.IsOutdated(_exePath, launcher))
        {
            if (afterSelfUpdate)
            {
                throw new UpdateException(UpdateFailure.LauncherMismatch, launcher.Path);
            }

            await ReplaceLauncherAsync(launcher, cancellation).ConfigureAwait(false);
            return new UpdateResult(manifest, LauncherReplaced: true, []);
        }

        var skipped = new List<string>();
        var files = ClientFiles(manifest, skipped);
        await UpdateFilesAsync(files, cancellation).ConfigureAwait(false);
        InstalledVersion.Write(_root, manifest.Version);
        _phase = UpdatePhase.Finished;
        return new UpdateResult(manifest, LauncherReplaced: false, skipped);
    }

    private async Task ReplaceLauncherAsync(ManifestEntry launcher, CancellationToken cancellation)
    {
        _phase = UpdatePhase.UpdatingLauncher;
        Progress.Start(1, launcher.Size);
        var newPath = SelfUpdate.NewPath(_exePath);
        await _downloader.DownloadVerifiedAsync(launcher, newPath, cancellation).ConfigureAwait(false);
        try
        {
            SelfUpdate.Swap(_exePath, newPath);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            throw new UpdateException(UpdateFailure.FileInUse, launcher.Path, exception);
        }
    }

    // The manifest's files without the launcher (it updates itself) and without player files.
    private List<ManifestEntry> ClientFiles(UpdateManifest manifest, List<string> skipped)
    {
        var exeName = Path.GetFileName(_exePath);
        var files = new List<ManifestEntry>();
        foreach (var entry in manifest.Files)
        {
            var isLauncher = entry.Path.Equals(manifest.Launcher?.Path, StringComparison.OrdinalIgnoreCase) ||
                             entry.Path.Equals(exeName, StringComparison.OrdinalIgnoreCase);
            if (isLauncher)
            {
                continue;
            }

            if (ProtectedFiles.IsProtected(entry.Path))
            {
                skipped.Add(entry.Path);
                continue;
            }

            files.Add(entry);
        }

        return files;
    }

    private async Task UpdateFilesAsync(List<ManifestEntry> files, CancellationToken cancellation)
    {
        var cache = HashCache.Load(Path.Combine(_root, ProtectedFiles.WorkFolder, HashCacheFile));
        var scanner = new FileScanner(_root, cache);
        try
        {
            _phase = UpdatePhase.Scanning;
            Progress.Start(files.Count, 0);
            var outdated = await Task.Run(() => scanner.FindOutdated(files, path =>
            {
                Progress.SetCurrentFile(path);
                Progress.FileDone();
            }, cancellation), cancellation).ConfigureAwait(false);

            _phase = UpdatePhase.Downloading;
            await _downloader.DownloadAllAsync(outdated, scanner.Remember, cancellation).ConfigureAwait(false);
        }
        finally
        {
            cache.Save();
        }
    }
}

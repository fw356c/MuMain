using System.Security.Cryptography;

namespace MuLauncher.Core;

/// <summary>
/// Downloads files of the channel into the work folder, checks size and SHA-256, and only then moves each over the
/// client's file: an interrupted update leaves every file either old or new, never half-written.
/// </summary>
public sealed class UpdateDownloader
{
    public const int MaxParallelDownloads = 4;
    public const int MaxAttempts = 3;
    private const string FilesFolder = "files/";
    private const string DownloadFolder = "download";
    private const string PartialExtension = ".part";
    private const int BufferSize = 1 << 16;
    private static readonly TimeSpan StallTimeout = TimeSpan.FromSeconds(60);
    private static readonly TimeSpan RetryDelay = TimeSpan.FromSeconds(2);

    private readonly HttpClient _http;
    private readonly Uri _channelUrl;
    private readonly string _root;
    private readonly UpdateProgress _progress;

    public UpdateDownloader(HttpClient http, Uri channelUrl, string root, UpdateProgress progress)
    {
        _http = http;
        _channelUrl = channelUrl;
        _root = root;
        _progress = progress;
    }

    /// <summary>The URL of a file of the channel: files/ and its path, each segment URL-encoded.</summary>
    public static Uri FileUrl(Uri channelUrl, string relativePath)
    {
        var encoded = string.Join('/', relativePath.Split('/').Select(Uri.EscapeDataString));
        return new Uri(channelUrl, FilesFolder + encoded);
    }

    /// <summary>Downloads and installs `entries`, a few at a time; `onInstalled` runs after each file is in place.</summary>
    public async Task DownloadAllAsync(IReadOnlyList<ManifestEntry> entries, Action<ManifestEntry> onInstalled, CancellationToken cancellation)
    {
        var workFolder = Path.Combine(_root, ProtectedFiles.WorkFolder, DownloadFolder);
        ResetFolder(workFolder);
        _progress.Start(entries.Count, entries.Sum(entry => entry.Size));

        var options = new ParallelOptions { MaxDegreeOfParallelism = MaxParallelDownloads, CancellationToken = cancellation };
        await Parallel.ForEachAsync(entries.Select((entry, index) => (entry, index)), options, async (item, token) =>
        {
            var partial = Path.Combine(workFolder, item.index + PartialExtension);
            await DownloadVerifiedAsync(item.entry, partial, token).ConfigureAwait(false);
            Install(partial, ClientPath.Resolve(_root, item.entry.Path), item.entry.Path);
            onInstalled(item.entry);
            _progress.FileDone();
        }).ConfigureAwait(false);

        ResetFolder(workFolder);
    }

    /// <summary>Downloads `entry` to `destination` and checks it, with up to <see cref="MaxAttempts"/> attempts.</summary>
    public async Task DownloadVerifiedAsync(ManifestEntry entry, string destination, CancellationToken cancellation)
    {
        _progress.SetCurrentFile(entry.Path);
        for (var attempt = 1; ; attempt++)
        {
            long received = 0;
            try
            {
                await DownloadOnceAsync(entry, destination, count =>
                {
                    received += count;
                    _progress.AddBytes(count);
                }, cancellation).ConfigureAwait(false);
                return;
            }
            catch (Exception exception) when (IsRetryable(exception, cancellation))
            {
                _progress.AddBytes(-received);
                TryDelete(destination);
                if (attempt >= MaxAttempts)
                {
                    throw AsUpdateException(exception, entry.Path);
                }
            }

            await Task.Delay(RetryDelay, cancellation).ConfigureAwait(false);
        }
    }

    private async Task DownloadOnceAsync(ManifestEntry entry, string destination, Action<long> onBytes, CancellationToken cancellation)
    {
        using var stall = CancellationTokenSource.CreateLinkedTokenSource(cancellation);
        stall.CancelAfter(StallTimeout);
        using var response = await _http.GetAsync(FileUrl(_channelUrl, entry.Path), HttpCompletionOption.ResponseHeadersRead, stall.Token).ConfigureAwait(false);
        response.EnsureSuccessStatusCode();

        Directory.CreateDirectory(Path.GetDirectoryName(destination)!);
        using var hash = IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
        long size = 0;
        await using (var source = await response.Content.ReadAsStreamAsync(stall.Token).ConfigureAwait(false))
        await using (var target = new FileStream(destination, FileMode.Create, FileAccess.Write, FileShare.None, BufferSize, useAsync: true))
        {
            var buffer = new byte[BufferSize];
            int read;
            while ((read = await source.ReadAsync(buffer, stall.Token).ConfigureAwait(false)) > 0)
            {
                stall.CancelAfter(StallTimeout);
                size += read;
                if (size > entry.Size)
                {
                    throw new UpdateException(UpdateFailure.HashMismatch, entry.Path);
                }

                hash.AppendData(buffer, 0, read);
                await target.WriteAsync(buffer.AsMemory(0, read), stall.Token).ConfigureAwait(false);
                onBytes(read);
            }
        }

        if (size != entry.Size || Convert.ToHexStringLower(hash.GetHashAndReset()) != entry.Sha256)
        {
            throw new UpdateException(UpdateFailure.HashMismatch, entry.Path);
        }
    }

    private static void Install(string partial, string destination, string relativePath)
    {
        try
        {
            Directory.CreateDirectory(Path.GetDirectoryName(destination)!);
            File.Move(partial, destination, overwrite: true);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            throw new UpdateException(UpdateFailure.FileInUse, relativePath, exception);
        }
    }

    private static bool IsRetryable(Exception exception, CancellationToken cancellation) => exception switch
    {
        UpdateException update => update.Failure == UpdateFailure.HashMismatch,
        HttpRequestException or IOException => true,
        OperationCanceledException => !cancellation.IsCancellationRequested,
        _ => false,
    };

    private static UpdateException AsUpdateException(Exception exception, string relativePath) => exception is UpdateException update
        ? update
        : new UpdateException(UpdateFailure.ServerUnavailable, relativePath, exception);

    private static void ResetFolder(string folder)
    {
        try
        {
            if (Directory.Exists(folder))
            {
                Directory.Delete(folder, recursive: true);
            }
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            // A leftover partial file is overwritten by the next download of the same index.
        }
    }

    private static void TryDelete(string path)
    {
        try
        {
            File.Delete(path);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
        }
    }
}

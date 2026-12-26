namespace MuLauncher.Core;

/// <summary>Finds the files of the manifest that are missing or differ in the client folder.</summary>
public sealed class FileScanner
{
    private readonly string _root;
    private readonly HashCache _cache;

    public FileScanner(string root, HashCache cache)
    {
        _root = root;
        _cache = cache;
    }

    public static ScanDecision Decide(bool exists, long localSize, ManifestEntry entry)
    {
        if (!exists)
        {
            return ScanDecision.Missing;
        }

        return localSize == entry.Size ? ScanDecision.CompareHash : ScanDecision.SizeDiffers;
    }

    /// <summary>The entries to download; `onFile` is told each file as it is checked.</summary>
    public List<ManifestEntry> FindOutdated(IEnumerable<ManifestEntry> entries, Action<string>? onFile, CancellationToken cancellation)
    {
        var outdated = new List<ManifestEntry>();
        foreach (var entry in entries)
        {
            cancellation.ThrowIfCancellationRequested();
            onFile?.Invoke(entry.Path);
            if (!IsCurrent(entry))
            {
                outdated.Add(entry);
            }
        }

        return outdated;
    }

    /// <summary>Remembers the hash of a file just written with the manifest's content.</summary>
    public void Remember(ManifestEntry entry)
    {
        var info = new FileInfo(ClientPath.Resolve(_root, entry.Path));
        _cache.Set(entry.Path, info.Length, info.LastWriteTimeUtc.Ticks, entry.Sha256);
    }

    private bool IsCurrent(ManifestEntry entry)
    {
        var info = new FileInfo(ClientPath.Resolve(_root, entry.Path));
        var exists = info.Exists;
        if (Decide(exists, exists ? info.Length : 0, entry) != ScanDecision.CompareHash)
        {
            return false;
        }

        var ticks = info.LastWriteTimeUtc.Ticks;
        if (!_cache.TryGet(entry.Path, info.Length, ticks, out var sha256))
        {
            try
            {
                sha256 = FileHash.ComputeSha256(info.FullName);
            }
            catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
            {
                return false;
            }

            _cache.Set(entry.Path, info.Length, ticks, sha256);
        }

        return sha256 == entry.Sha256;
    }
}

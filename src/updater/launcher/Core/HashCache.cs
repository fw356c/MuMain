using System.Text.Json;

namespace MuLauncher.Core;

/// <summary>
/// The SHA-256 of each client file as last seen, with its size and modification time, so a start without changes
/// doesn't hash the whole client again. A file whose size or time changed is hashed again.
/// </summary>
public sealed class HashCache
{
    private readonly string _path;
    private readonly Dictionary<string, CachedHash> _entries;
    private readonly object _lock = new();

    private HashCache(string path, Dictionary<string, CachedHash> entries)
    {
        _path = path;
        _entries = entries;
    }

    /// <summary>The cache in `path`; empty when the file is missing or unreadable.</summary>
    public static HashCache Load(string path)
    {
        try
        {
            var entries = JsonSerializer.Deserialize<Dictionary<string, CachedHash>>(File.ReadAllBytes(path));
            return new HashCache(path, new Dictionary<string, CachedHash>(entries ?? [], StringComparer.OrdinalIgnoreCase));
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or JsonException)
        {
            return new HashCache(path, new Dictionary<string, CachedHash>(StringComparer.OrdinalIgnoreCase));
        }
    }

    public bool TryGet(string relativePath, long size, long lastWriteTicks, out string sha256)
    {
        lock (_lock)
        {
            if (_entries.TryGetValue(relativePath, out var entry) && entry.Size == size && entry.LastWriteTicks == lastWriteTicks)
            {
                sha256 = entry.Sha256;
                return true;
            }
        }

        sha256 = string.Empty;
        return false;
    }

    public void Set(string relativePath, long size, long lastWriteTicks, string sha256)
    {
        lock (_lock)
        {
            _entries[relativePath] = new CachedHash(size, lastWriteTicks, sha256);
        }
    }

    /// <summary>Writes the cache; a failure only costs a full hash at the next start.</summary>
    public void Save()
    {
        try
        {
            Directory.CreateDirectory(Path.GetDirectoryName(_path)!);
            byte[] json;
            lock (_lock)
            {
                json = JsonSerializer.SerializeToUtf8Bytes(_entries);
            }

            File.WriteAllBytes(_path, json);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
        }
    }

    private sealed record CachedHash(long Size, long LastWriteTicks, string Sha256);
}

using System.IO.Compression;

namespace MuManifestTool;

/// <summary>A pack of the Android data channel: a zip with many data files, named after its content.</summary>
public sealed record DataPack(string Name, long Size, string Sha256);

/// <summary>
/// Packs data files, in path order, into zips of about <see cref="PackBytes"/> of files each: the app downloads a whole
/// game that way, a few dozen requests instead of thousands, and a third smaller.
/// </summary>
public sealed class DataPackBuilder(string packsDirectory)
{
    public const string PacksFolderName = "packs";

    /// <summary>The files' size that fills a pack: small enough to be taken apart beside the others on a phone.</summary>
    public const long PackBytes = 24L * 1024 * 1024;

    private const int NameLength = 16;

    // The same content gives the same pack, whenever it is built.
    private static readonly DateTimeOffset EntryTime = new(2000, 1, 1, 0, 0, 0, TimeSpan.Zero);

    /// <summary>Writes the packs; returns them and, for each file, the index of its pack.</summary>
    public (List<DataPack> Packs, Dictionary<string, int> PackOf) Build(string root, IEnumerable<string> relativePaths)
    {
        Directory.CreateDirectory(packsDirectory);
        var packs = new List<DataPack>();
        var packOf = new Dictionary<string, int>(StringComparer.Ordinal);
        var files = new List<string>();
        var bytes = 0L;
        foreach (var path in relativePaths)
        {
            var size = new FileInfo(ClientManifestBuilder.ToFullPath(root, path)).Length;
            if (files.Count > 0 && bytes + size > PackBytes)
            {
                Add();
            }

            files.Add(path);
            bytes += size;
        }

        if (files.Count > 0)
        {
            Add();
        }

        return (packs, packOf);

        void Add()
        {
            files.ForEach(path => packOf[path] = packs.Count);
            packs.Add(WritePack(root, files));
            files.Clear();
            bytes = 0;
        }
    }

    private DataPack WritePack(string root, List<string> files)
    {
        var temporary = Path.Combine(packsDirectory, "pack.new");
        using (var stream = File.Create(temporary))
        using (var zip = new ZipArchive(stream, ZipArchiveMode.Create))
        {
            foreach (var path in files)
            {
                var entry = zip.CreateEntry(path, CompressionLevel.SmallestSize);
                entry.LastWriteTime = EntryTime;
                using var target = entry.Open();
                using var source = File.OpenRead(ClientManifestBuilder.ToFullPath(root, path));
                source.CopyTo(target);
            }
        }

        var sha256 = FileHasher.Sha256Hex(temporary);
        var name = sha256[..NameLength] + ".zip";
        File.Move(temporary, Path.Combine(packsDirectory, name), overwrite: true);
        return new DataPack(name, new FileInfo(Path.Combine(packsDirectory, name)).Length, sha256);
    }
}

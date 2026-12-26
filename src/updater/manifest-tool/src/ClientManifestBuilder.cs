namespace MuManifestTool;

/// <summary>
/// Builds the PC channel from a packaged client folder: outDir/manifest.json lists every shipped file with its size
/// and SHA-256, and outDir/files/ holds a copy of each under its client-relative path.
/// </summary>
public sealed class ClientManifestBuilder(ExclusionList exclusions)
{
    public const string ManifestFileName = "manifest.json";
    public const string FilesFolderName = "files";
    public const string LauncherPath = "MuLauncher.exe";
    public const string DefaultLaunch = "Main.exe";

    public ClientManifestResult Build(string clientDirectory, string outDirectory, string version, string launch)
    {
        var clientRoot = Path.GetFullPath(clientDirectory);
        if (!Directory.Exists(clientRoot))
        {
            throw new DirectoryNotFoundException($"Client folder not found: {clientRoot}");
        }

        if (!File.Exists(Path.Combine(clientRoot, launch)))
        {
            throw new FileNotFoundException($"The game executable '{launch}' isn't in the client folder.");
        }

        var filesRoot = Path.Combine(outDirectory, FilesFolderName);
        Directory.CreateDirectory(filesRoot);

        var (shipped, excludedCount) = CollectShippedFiles(clientRoot);
        var hasLauncher = shipped.Remove(LauncherPath);
        var manifestPath = Path.Combine(outDirectory, ManifestFileName);
        ManifestJson.Write(manifestPath, writer =>
        {
            writer.WriteString("version", version);
            if (hasLauncher)
            {
                writer.WriteStartObject("launcher");
                ManifestJson.WriteFileEntry(writer, LauncherPath, Path.Combine(clientRoot, LauncherPath));
                writer.WriteEndObject();
            }

            writer.WriteStartArray("files");
            foreach (var relativePath in shipped)
            {
                writer.WriteStartObject();
                ManifestJson.WriteFileEntry(writer, relativePath, ToFullPath(clientRoot, relativePath));
                writer.WriteEndObject();
            }

            writer.WriteEndArray();
            writer.WriteString("launch", launch);
        });

        CopyFiles(clientRoot, filesRoot, hasLauncher ? shipped.Append(LauncherPath) : shipped);
        return new ClientManifestResult(manifestPath, version, shipped.Count, excludedCount, hasLauncher);
    }

    /// <summary>The client-relative paths ('/' separators) of the files the manifest lists, in ordinal order.</summary>
    public (List<string> Shipped, int ExcludedCount) CollectShippedFiles(string clientRoot)
    {
        var shipped = new List<string>();
        var excludedCount = 0;
        foreach (var fullPath in Directory.EnumerateFiles(clientRoot, "*", SearchOption.AllDirectories))
        {
            var relativePath = Path.GetRelativePath(clientRoot, fullPath).Replace(Path.DirectorySeparatorChar, '/');
            if (exclusions.IsExcluded(relativePath))
            {
                excludedCount++;
                continue;
            }

            shipped.Add(relativePath);
        }

        shipped.Sort(StringComparer.Ordinal);
        return (shipped, excludedCount);
    }

    private static void CopyFiles(string clientRoot, string filesRoot, IEnumerable<string> relativePaths)
    {
        foreach (var relativePath in relativePaths)
        {
            var target = ToFullPath(filesRoot, relativePath);
            Directory.CreateDirectory(Path.GetDirectoryName(target)!);
            File.Copy(ToFullPath(clientRoot, relativePath), target, overwrite: true);
        }
    }

    private static string ToFullPath(string root, string relativePath) =>
        Path.Combine(root, relativePath.Replace('/', Path.DirectorySeparatorChar));
}

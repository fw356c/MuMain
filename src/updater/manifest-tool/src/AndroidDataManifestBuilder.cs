namespace MuManifestTool;

/// <summary>
/// Builds the Android data channel from the assets an APK carries (android/stage.sh's apk/assets): outDir/manifest.json
/// lists every file with its size and SHA-256, like the PC manifest, plus the APK version it was built with
/// ("engine") and the oldest APK version that reads it ("minEngine"); outDir/files/ holds a copy of each file. The app
/// downloads the files that differ from its own APK's assets, which its baseline lists: the same manifest, or, for an
/// APK that leaves folders of the data to the download, a manifest of the rest. The files of those folders are in packs
/// too (<see cref="DataPackBuilder"/>), each with the index of its pack.
/// </summary>
public sealed class AndroidDataManifestBuilder(ExclusionList exclusions)
{
    public const string ManifestFileName = "manifest.json";

    /// <summary>What the APK itself still carries, with <c>--downloaded</c>; for the APK, not for the channel.</summary>
    public const string BaselineFileName = "apk-baseline.json";

    public ClientManifestResult Build(string assetsDirectory, string outDirectory, string version, int engine,
                                      int minEngine, IReadOnlyCollection<string>? downloadedFolders = null)
    {
        var assetsRoot = Path.GetFullPath(assetsDirectory);
        if (!Directory.Exists(assetsRoot))
        {
            throw new DirectoryNotFoundException($"Assets folder not found: {assetsRoot}");
        }

        if (minEngine <= 0 || minEngine > engine)
        {
            throw new ArgumentException($"--min-engine {minEngine} must be between 1 and --engine {engine}.");
        }

        var filesRoot = Path.Combine(outDirectory, ClientManifestBuilder.FilesFolderName);
        Directory.CreateDirectory(filesRoot);

        var (shipped, excludedCount) = new ClientManifestBuilder(exclusions).CollectShippedFiles(assetsRoot);
        var downloaded = shipped.Where(path => IsIn(downloadedFolders, path)).ToList();
        var (packs, packOf) = new DataPackBuilder(Path.Combine(outDirectory, DataPackBuilder.PacksFolderName))
            .Build(assetsRoot, downloaded);
        var manifestPath = Path.Combine(outDirectory, ManifestFileName);
        WriteManifest(manifestPath, assetsRoot, version, engine, minEngine, shipped, packs, packOf);
        if (downloadedFolders is not null)
        {
            WriteManifest(Path.Combine(outDirectory, BaselineFileName), assetsRoot, version, engine, minEngine,
                          shipped.Except(downloaded), [], packOf);
        }

        ClientManifestBuilder.CopyFiles(assetsRoot, filesRoot, shipped);
        return new ClientManifestResult(manifestPath, version, shipped.Count, excludedCount, HasLauncher: false);
    }

    private static bool IsIn(IReadOnlyCollection<string>? folders, string path) =>
        folders is not null && folders.Any(folder => path.StartsWith(folder + "/", StringComparison.Ordinal));

    private static void WriteManifest(string manifestPath, string assetsRoot, string version, int engine, int minEngine,
                                      IEnumerable<string> files, List<DataPack> packs, Dictionary<string, int> packOf)
    {
        ManifestJson.Write(manifestPath, writer =>
        {
            writer.WriteString("version", version);
            writer.WriteNumber("engine", engine);
            writer.WriteNumber("minEngine", minEngine);
            writer.WriteStartArray("packs");
            foreach (var pack in packs)
            {
                writer.WriteStartObject();
                writer.WriteString("name", pack.Name);
                writer.WriteNumber("size", pack.Size);
                writer.WriteString("sha256", pack.Sha256);
                writer.WriteEndObject();
            }

            writer.WriteEndArray();
            writer.WriteStartArray("files");
            foreach (var relativePath in files)
            {
                writer.WriteStartObject();
                ManifestJson.WriteFileEntry(writer, relativePath,
                                            ClientManifestBuilder.ToFullPath(assetsRoot, relativePath));
                if (packOf.TryGetValue(relativePath, out var pack))
                {
                    writer.WriteNumber("pack", pack);
                }

                writer.WriteEndObject();
            }

            writer.WriteEndArray();
        });
    }
}

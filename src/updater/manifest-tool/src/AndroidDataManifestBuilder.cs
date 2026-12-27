namespace MuManifestTool;

/// <summary>
/// Builds the Android data channel from the assets an APK carries (android/stage.sh's apk/assets): outDir/manifest.json
/// lists every file with its size and SHA-256, like the PC manifest, plus the APK version it was built with
/// ("engine") and the oldest APK version that reads it ("minEngine"); outDir/files/ holds a copy of each file. The app
/// downloads the files that differ from its own APK's assets; the same manifest goes into the APK as its baseline.
/// </summary>
public sealed class AndroidDataManifestBuilder(ExclusionList exclusions)
{
    public const string ManifestFileName = "manifest.json";

    public ClientManifestResult Build(string assetsDirectory, string outDirectory, string version, int engine,
                                      int minEngine)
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
        var manifestPath = Path.Combine(outDirectory, ManifestFileName);
        ManifestJson.Write(manifestPath, writer =>
        {
            writer.WriteString("version", version);
            writer.WriteNumber("engine", engine);
            writer.WriteNumber("minEngine", minEngine);
            writer.WriteStartArray("files");
            foreach (var relativePath in shipped)
            {
                writer.WriteStartObject();
                ManifestJson.WriteFileEntry(writer, relativePath,
                                            ClientManifestBuilder.ToFullPath(assetsRoot, relativePath));
                writer.WriteEndObject();
            }

            writer.WriteEndArray();
        });

        ClientManifestBuilder.CopyFiles(assetsRoot, filesRoot, shipped);
        return new ClientManifestResult(manifestPath, version, shipped.Count, excludedCount, HasLauncher: false);
    }
}

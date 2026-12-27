namespace MuManifestTool;

/// <summary>
/// Builds the Android channel: outDir/android.json describes the APK, copied next to it as MuMain-&lt;versionCode&gt;.apk.
/// "minVersionCode", when given, is the oldest installed APK that doesn't need this one (its native code reads the data
/// channel's files); "engineHash" names the native code's sources, so the next build can tell whether they changed.
/// </summary>
public static class AndroidManifestBuilder
{
    public const string ManifestFileName = "android.json";

    public static string ApkFileName(int versionCode) => $"MuMain-{versionCode}.apk";

    public static string Build(string apkPath, string outDirectory, int versionCode, string versionName,
                               int? minVersionCode = null, string? engineHash = null)
    {
        if (!File.Exists(apkPath))
        {
            throw new FileNotFoundException($"APK not found: {apkPath}");
        }

        Directory.CreateDirectory(outDirectory);
        var apkName = ApkFileName(versionCode);
        var copiedApk = Path.Combine(outDirectory, apkName);
        File.Copy(apkPath, copiedApk, overwrite: true);

        var manifestPath = Path.Combine(outDirectory, ManifestFileName);
        ManifestJson.Write(manifestPath, writer =>
        {
            writer.WriteNumber("versionCode", versionCode);
            writer.WriteString("versionName", versionName);
            writer.WriteString("apk", apkName);
            writer.WriteNumber("size", new FileInfo(copiedApk).Length);
            writer.WriteString("sha256", FileHasher.Sha256Hex(copiedApk));
            if (minVersionCode is { } minimum)
            {
                writer.WriteNumber("minVersionCode", minimum);
            }

            if (!string.IsNullOrWhiteSpace(engineHash))
            {
                writer.WriteString("engineHash", engineHash);
            }
        });
        return manifestPath;
    }
}

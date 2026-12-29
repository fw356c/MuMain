using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

namespace MuManifestTool.Tests;

/// <summary>Hashing, exclusions, the two manifests and the sign/verify round trip.</summary>
public static class ManifestToolTests
{
    private static readonly string[] SampleExclusions = ["# comment", "config.ini", "*.log", "Screenshots/", "*.pdb"];

    public static IEnumerable<(string Name, Action Test)> All() =>
    [
        (nameof(HashIsLowercaseSha256Hex), HashIsLowercaseSha256Hex),
        (nameof(ExclusionsMatchNamesPathsAndFolders), ExclusionsMatchNamesPathsAndFolders),
        (nameof(DefaultExclusionsLoad), DefaultExclusionsLoad),
        (nameof(ClientManifestListsShippedFilesAndCopiesThem), ClientManifestListsShippedFilesAndCopiesThem),
        (nameof(AndroidManifestDescribesTheCopiedApk), AndroidManifestDescribesTheCopiedApk),
        (nameof(AndroidManifestCarriesTheEngineFields), AndroidManifestCarriesTheEngineFields),
        (nameof(AndroidDataManifestListsTheAssets), AndroidDataManifestListsTheAssets),
        (nameof(AndroidDataPacksTheDownloadedFolders), AndroidDataPacksTheDownloadedFolders),
        (nameof(AndroidDataCommandSignsAndChecksEngines), AndroidDataCommandSignsAndChecksEngines),
        (nameof(SignatureRoundTripsAndRejectsTampering), SignatureRoundTripsAndRejectsTampering),
        (nameof(PlaceholderPublicKeyIsRefused), PlaceholderPublicKeyIsRefused),
        (nameof(CommandLineSignsAndVerifies), CommandLineSignsAndVerifies),
    ];

    private static void HashIsLowercaseSha256Hex()
    {
        using var folder = new TemporaryFolder();
        var path = folder.Write("abc.txt", "abc");
        Assert.Equal("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", FileHasher.Sha256Hex(path),
                     "sha256(abc)");
    }

    private static void ExclusionsMatchNamesPathsAndFolders()
    {
        var exclusions = new ExclusionList(SampleExclusions.Append("Data/Local/secret.bin"));
        Assert.True(exclusions.IsExcluded("config.ini"), "config.ini excluded");
        Assert.True(exclusions.IsExcluded("CONFIG.INI"), "matching ignores case");
        Assert.True(exclusions.IsExcluded("sub/MuError.log"), "*.log excluded anywhere");
        Assert.True(exclusions.IsExcluded("Screenshots/Screen(01_01-00_00)-0001.jpg"), "Screenshots/ excluded");
        Assert.True(exclusions.IsExcluded("Data/Local/secret.bin"), "path pattern excluded");
        Assert.True(!exclusions.IsExcluded("Data/Screenshots/a.jpg"), "folder patterns start at the client root");
        Assert.True(!exclusions.IsExcluded("Data/Interface/a.ozj"), "game data shipped");
        Assert.True(!exclusions.IsExcluded("config.ini.template"), "a longer name isn't the excluded one");
        Assert.True(!exclusions.IsExcluded("Main.exe"), "game executable shipped");
    }

    private static void DefaultExclusionsLoad()
    {
        var exclusions = ExclusionList.LoadDefault();
        Assert.True(exclusions.IsExcluded("config.ini"), "default list keeps config.ini");
        Assert.True(!exclusions.IsExcluded("Data/Local/Text.bmd"), "default list ships data");
    }

    private static void ClientManifestListsShippedFilesAndCopiesThem()
    {
        using var client = new TemporaryFolder();
        using var output = new TemporaryFolder();
        client.Write("Main.exe", "game");
        client.Write("MuLauncher.exe", "launcher");
        client.Write("config.ini", "player settings");
        client.Write("MuError.log", "log");
        client.Write("Data/Interface/b file.ozj", "bb");
        client.Write("Data/Interface/a.ozj", "a");

        var builder = new ClientManifestBuilder(new ExclusionList(SampleExclusions));
        var result = builder.Build(client.Path, output.Path, "0.1.7", ClientManifestBuilder.DefaultLaunch);

        Assert.Equal(3, result.FileCount, "listed files");
        Assert.Equal(2, result.ExcludedCount, "excluded files");
        Assert.True(result.HasLauncher, "launcher found");

        var bytes = File.ReadAllBytes(result.ManifestPath);
        Assert.True(bytes[0] == (byte)'{', "no BOM");
        using var document = JsonDocument.Parse(bytes);
        var root = document.RootElement;
        Assert.Equal("0.1.7", root.GetProperty("version").GetString(), "version");
        Assert.Equal("Main.exe", root.GetProperty("launch").GetString(), "launch");
        Assert.Equal("MuLauncher.exe", root.GetProperty("launcher").GetProperty("path").GetString(), "launcher path");
        Assert.Equal(8L, root.GetProperty("launcher").GetProperty("size").GetInt64(), "launcher size");

        var paths = root.GetProperty("files").EnumerateArray().Select(entry => entry.GetProperty("path").GetString())
                        .ToList();
        Assert.Equal("Data/Interface/a.ozj|Data/Interface/b file.ozj|Main.exe", string.Join('|', paths),
                     "sorted '/' paths without excluded files or the launcher");

        var first = root.GetProperty("files")[0];
        Assert.Equal(FileHasher.Sha256Hex(Path.Combine(client.Path, "Data/Interface/a.ozj")),
                     first.GetProperty("sha256").GetString(), "file hash");
        Assert.True(File.Exists(Path.Combine(output.Path, "files", "Data", "Interface", "b file.ozj")), "file copied");
        Assert.True(File.Exists(Path.Combine(output.Path, "files", "MuLauncher.exe")), "launcher copied");
        Assert.True(!File.Exists(Path.Combine(output.Path, "files", "config.ini")), "excluded file not copied");
    }

    private static void AndroidManifestDescribesTheCopiedApk()
    {
        using var input = new TemporaryFolder();
        using var output = new TemporaryFolder();
        var apk = input.Write("app-release.apk", "apk bytes");

        var manifestPath = AndroidManifestBuilder.Build(apk, output.Path, 52, "0.1.52");

        using var document = JsonDocument.Parse(File.ReadAllBytes(manifestPath));
        var root = document.RootElement;
        Assert.Equal(52, root.GetProperty("versionCode").GetInt32(), "versionCode");
        Assert.Equal("0.1.52", root.GetProperty("versionName").GetString(), "versionName");
        Assert.Equal("MuMain-52.apk", root.GetProperty("apk").GetString(), "apk name");
        Assert.Equal(9L, root.GetProperty("size").GetInt64(), "apk size");
        Assert.Equal(FileHasher.Sha256Hex(apk), root.GetProperty("sha256").GetString(), "apk hash");
        Assert.True(File.Exists(Path.Combine(output.Path, "MuMain-52.apk")), "apk copied");
    }

    private static void AndroidManifestCarriesTheEngineFields()
    {
        using var input = new TemporaryFolder();
        using var output = new TemporaryFolder();
        var apk = input.Write("app-release.apk", "apk bytes");

        var plain = AndroidManifestBuilder.Build(apk, output.Path, 52, "0.1.52");
        using (var document = JsonDocument.Parse(File.ReadAllBytes(plain)))
        {
            Assert.True(!document.RootElement.TryGetProperty("minVersionCode", out _), "no minVersionCode by default");
            Assert.True(!document.RootElement.TryGetProperty("engineHash", out _), "no engineHash by default");
        }

        var withEngine = AndroidManifestBuilder.Build(apk, output.Path, 52, "0.1.52", 48, "abc123");
        using var engineDocument = JsonDocument.Parse(File.ReadAllBytes(withEngine));
        Assert.Equal(48, engineDocument.RootElement.GetProperty("minVersionCode").GetInt32(), "minVersionCode");
        Assert.Equal("abc123", engineDocument.RootElement.GetProperty("engineHash").GetString(), "engineHash");
    }

    private static void AndroidDataManifestListsTheAssets()
    {
        using var assets = new TemporaryFolder();
        using var output = new TemporaryFolder();
        assets.Write("Data/Local/Text.json", "text");
        assets.Write("Data/Interface/a b.rml", "rml");
        assets.Write("config.ini.template", "defaults");
        assets.Write("data-manifest.json", "{}");

        var builder = new AndroidDataManifestBuilder(ExclusionList.LoadDefault());
        var result = builder.Build(assets.Path, output.Path, "0.1.70", 70, 65);

        Assert.Equal(3, result.FileCount, "listed files");
        using var document = JsonDocument.Parse(File.ReadAllBytes(result.ManifestPath));
        var root = document.RootElement;
        Assert.Equal("0.1.70", root.GetProperty("version").GetString(), "version");
        Assert.Equal(70, root.GetProperty("engine").GetInt32(), "engine");
        Assert.Equal(65, root.GetProperty("minEngine").GetInt32(), "minEngine");
        var paths = root.GetProperty("files").EnumerateArray().Select(entry => entry.GetProperty("path").GetString());
        Assert.Equal("Data/Interface/a b.rml|Data/Local/Text.json|config.ini.template", string.Join('|', paths),
                     "sorted paths without the APK's baseline file");
        Assert.True(File.Exists(Path.Combine(output.Path, "files", "Data", "Interface", "a b.rml")), "file copied");
        Assert.True(!File.Exists(Path.Combine(output.Path, "files", "data-manifest.json")), "baseline not copied");
    }

    private static void AndroidDataPacksTheDownloadedFolders()
    {
        using var assets = new TemporaryFolder();
        using var output = new TemporaryFolder();
        assets.Write("Data/Local/Text.json", "text");
        assets.Write("Data/big1.bin", new string('a', (int)(DataPackBuilder.PackBytes / 2) + 1));
        assets.Write("Data/big2.bin", new string('b', (int)(DataPackBuilder.PackBytes / 2) + 1));
        assets.Write("fonts/a.ttf", "font");
        assets.Write("shaders/a.spv", "shader");

        var builder = new AndroidDataManifestBuilder(ExclusionList.LoadDefault());
        var result = builder.Build(assets.Path, output.Path, "0.1.70", 70, 70, ["Data", "fonts"]);

        using var document = JsonDocument.Parse(File.ReadAllBytes(result.ManifestPath));
        var packs = document.RootElement.GetProperty("packs").EnumerateArray().ToList();
        Assert.Equal(2, packs.Count, "packs");
        foreach (var entry in document.RootElement.GetProperty("files").EnumerateArray())
        {
            var path = entry.GetProperty("path").GetString()!;
            if (path == "shaders/a.spv")
            {
                Assert.True(!entry.TryGetProperty("pack", out _), "the APK's own file is in no pack");
                continue;
            }

            var pack = packs[entry.GetProperty("pack").GetInt32()];
            var file = Path.Combine(output.Path, "packs", pack.GetProperty("name").GetString()!);
            Assert.Equal(pack.GetProperty("sha256").GetString(), FileHasher.Sha256Hex(file), "pack hash");
            Assert.Equal(pack.GetProperty("size").GetInt64(), new FileInfo(file).Length, "pack size");
            using var zip = System.IO.Compression.ZipFile.OpenRead(file);
            Assert.Equal(entry.GetProperty("size").GetInt64(), zip.GetEntry(path)!.Length, path + " in its pack");
        }

        using var baseline = JsonDocument.Parse(File.ReadAllBytes(Path.Combine(output.Path, "apk-baseline.json")));
        var kept = baseline.RootElement.GetProperty("files").EnumerateArray().Select(entry => entry.GetProperty("path").GetString());
        Assert.Equal("shaders/a.spv", string.Join('|', kept), "what the APK keeps");
    }

    private static void AndroidDataCommandSignsAndChecksEngines()
    {
        using var folder = new TemporaryFolder();
        var (privatePem, publicPem) = NewKeyPair();
        var keyPath = folder.Write("key.pem", privatePem);
        var publicPath = folder.Write("pub.pem", publicPem);
        folder.Write("assets/Data/a.txt", "a");
        var assets = Path.Combine(folder.Path, "assets");
        var outDirectory = Path.Combine(folder.Path, "android-data");

        var built = Program.Main(["android-data", assets, outDirectory, "--version", "0.1.9", "--engine", "9",
                                  "--min-engine", "9", "--key", keyPath]);
        var manifest = Path.Combine(outDirectory, "manifest.json");

        Assert.Equal(0, built, "android-data exit code");
        Assert.Equal(0, Program.Main(["verify", manifest, manifest + ".sig", publicPath]), "signature verifies");
        Assert.Equal(2, Program.Main(["android-data", assets, outDirectory, "--version", "0.1.9", "--engine", "9",
                                      "--min-engine", "10"]), "minEngine above engine is a usage error");
        Assert.Equal(2, Program.Main(["android-data", assets, outDirectory, "--version", "0.1.9", "--engine", "9"]),
                     "missing --min-engine is a usage error");
    }

    private static void SignatureRoundTripsAndRejectsTampering()
    {
        var (privatePem, publicPem) = NewKeyPair();
        var content = Encoding.UTF8.GetBytes("{\"version\":\"0.1.1\"}");

        var signature = ManifestSigner.Sign(content, privatePem);

        Assert.True(!signature.Contains('\n'), "signature on one line");
        Assert.True(ManifestSigner.Verify(content, signature + "\n", publicPem), "valid signature verifies");
        content[^2] = (byte)'2';
        Assert.True(!ManifestSigner.Verify(content, signature, publicPem), "tampered content fails");
        Assert.True(!ManifestSigner.Verify(content, "not base64!", publicPem), "garbage signature fails");
        var (_, otherPublicPem) = NewKeyPair();
        content[^2] = (byte)'1';
        Assert.True(!ManifestSigner.Verify(content, signature, otherPublicPem), "another key fails");
    }

    private static void PlaceholderPublicKeyIsRefused()
    {
        const string placeholder = "-----BEGIN PUBLIC KEY-----\nPLACEHOLDER\n-----END PUBLIC KEY-----\n";
        try
        {
            ManifestSigner.Verify([1, 2, 3], "AAAA", placeholder);
        }
        catch (CryptographicException)
        {
            return;
        }

        throw new InvalidOperationException("expected: the placeholder key throws");
    }

    private static void CommandLineSignsAndVerifies()
    {
        using var folder = new TemporaryFolder();
        var (privatePem, publicPem) = NewKeyPair();
        var keyPath = folder.Write("key.pem", privatePem);
        var publicPath = folder.Write("pub.pem", publicPem);
        var apk = folder.Write("app.apk", "apk");
        var outDirectory = Path.Combine(folder.Path, "android");

        var built = Program.Main(["android", apk, outDirectory, "--version-code", "3", "--version-name", "0.1.3",
                                  "--key", keyPath]);
        var manifest = Path.Combine(outDirectory, "android.json");
        var verified = Program.Main(["verify", manifest, manifest + ".sig", publicPath]);
        File.AppendAllText(manifest, " ");
        var tampered = Program.Main(["verify", manifest, manifest + ".sig", publicPath]);

        Assert.Equal(0, built, "android exit code");
        Assert.Equal(0, verified, "verify exit code");
        Assert.Equal(1, tampered, "verify exit code after tampering");
        Assert.Equal(2, Program.Main(["build", folder.Path]), "missing arguments are a usage error");
    }

    private static (string PrivatePem, string PublicPem) NewKeyPair()
    {
        using var key = ECDsa.Create(ECCurve.NamedCurves.nistP256);
        return (key.ExportPkcs8PrivateKeyPem(), key.ExportSubjectPublicKeyInfoPem());
    }
}

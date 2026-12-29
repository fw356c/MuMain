namespace MuManifestTool;

/// <summary>
/// Builds the signed update channels the launcher (PC) and the app (Android) read. Used by CI; usage in
/// src/updater/README.md.
/// </summary>
public static class Program
{
    private const int ExitSuccess = 0;
    private const int ExitFailure = 1;
    private const int ExitUsage = 2;

    private const string Usage = """
        Usage:
          MuManifestTool build <clientDir> <outDir> --version X [--launch Main.exe] [--key <pkcs8 pem>]
          MuManifestTool android <apk> <outDir> --version-code N --version-name S [--min-version-code M]
                                 [--engine-hash H] [--key <pkcs8 pem>]
          MuManifestTool android-data <assetsDir> <outDir> --version X --engine N --min-engine M
                                      [--downloaded <folder,folder>] [--key <pkcs8 pem>]
          MuManifestTool verify <file> <file.sig> <public key pem>
        """;

    public static int Main(string[] args)
    {
        if (args.Length == 0)
        {
            Console.Error.WriteLine(Usage);
            return ExitUsage;
        }

        try
        {
            var command = CommandLine.Parse(args.Skip(1));
            return args[0] switch
            {
                "build" => RunBuild(command),
                "android" => RunAndroid(command),
                "android-data" => RunAndroidData(command),
                "verify" => RunVerify(command),
                _ => UsageError($"Unknown command '{args[0]}'."),
            };
        }
        catch (UsageException exception)
        {
            return UsageError(exception.Message);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException
                                              or ArgumentException or System.Security.Cryptography.CryptographicException)
        {
            Console.Error.WriteLine($"error: {exception.Message}");
            return ExitFailure;
        }
    }

    private static int RunBuild(CommandLine command)
    {
        command.RequirePositionals(2);
        var builder = new ClientManifestBuilder(ExclusionList.LoadDefault());
        var result = builder.Build(command.Positionals[0], command.Positionals[1], command.Require("version"),
                                   command.Optional("launch") ?? ClientManifestBuilder.DefaultLaunch);
        Console.WriteLine($"manifest: {result.FileCount} files, {result.ExcludedCount} excluded, version {result.Version}");
        if (!result.HasLauncher)
        {
            Console.WriteLine($"warning: no {ClientManifestBuilder.LauncherPath} in the client folder; the manifest has no launcher entry");
        }

        SignIfKeyGiven(command, result.ManifestPath);
        return ExitSuccess;
    }

    private static int RunAndroid(CommandLine command)
    {
        command.RequirePositionals(2);
        var versionCode = PositiveNumber(command.Require("version-code"), "version-code");
        var minVersionText = command.Optional("min-version-code");
        int? minVersionCode = minVersionText is null ? null : PositiveNumber(minVersionText, "min-version-code");
        if (minVersionCode > versionCode)
        {
            throw new UsageException("--min-version-code can't be above --version-code.");
        }

        var manifestPath = AndroidManifestBuilder.Build(command.Positionals[0], command.Positionals[1], versionCode,
                                                        command.Require("version-name"), minVersionCode,
                                                        command.Optional("engine-hash"));
        Console.WriteLine($"android: {manifestPath}");
        SignIfKeyGiven(command, manifestPath);
        return ExitSuccess;
    }

    private static int RunAndroidData(CommandLine command)
    {
        command.RequirePositionals(2);
        var engine = PositiveNumber(command.Require("engine"), "engine");
        var minEngine = PositiveNumber(command.Require("min-engine"), "min-engine");
        if (minEngine > engine)
        {
            throw new UsageException("--min-engine can't be above --engine.");
        }

        var builder = new AndroidDataManifestBuilder(ExclusionList.LoadDefault());
        var downloaded = command.Optional("downloaded")?.Split(',', StringSplitOptions.RemoveEmptyEntries);
        var result = builder.Build(command.Positionals[0], command.Positionals[1], command.Require("version"), engine,
                                   minEngine, downloaded);
        Console.WriteLine($"android-data: {result.FileCount} files, {result.ExcludedCount} excluded, version " +
                          $"{result.Version}, engine {engine}, minEngine {minEngine}");
        SignIfKeyGiven(command, result.ManifestPath);
        return ExitSuccess;
    }

    private static int PositiveNumber(string text, string option)
    {
        if (!int.TryParse(text, out var number) || number <= 0)
        {
            throw new UsageException($"--{option} must be a positive integer.");
        }

        return number;
    }

    private static int RunVerify(CommandLine command)
    {
        command.RequirePositionals(3);
        var valid = ManifestSigner.Verify(File.ReadAllBytes(command.Positionals[0]),
                                          File.ReadAllText(command.Positionals[1]),
                                          File.ReadAllText(command.Positionals[2]));
        Console.WriteLine(valid ? "signature: valid" : "signature: INVALID");
        return valid ? ExitSuccess : ExitFailure;
    }

    private static void SignIfKeyGiven(CommandLine command, string filePath)
    {
        var keyPath = command.Optional("key");
        if (keyPath is null)
        {
            Console.WriteLine("warning: no --key given; the manifest is not signed and clients will refuse it");
            return;
        }

        var signaturePath = filePath + ManifestSigner.SignatureExtension;
        File.WriteAllText(signaturePath, ManifestSigner.Sign(File.ReadAllBytes(filePath), File.ReadAllText(keyPath)));
        Console.WriteLine($"signed: {signaturePath}");
    }

    private static int UsageError(string message)
    {
        Console.Error.WriteLine($"error: {message}");
        Console.Error.WriteLine(Usage);
        return ExitUsage;
    }
}

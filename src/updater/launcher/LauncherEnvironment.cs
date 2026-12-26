using System.Reflection;
using MuLauncher.Core;

namespace MuLauncher;

/// <summary>Where the launcher runs and what it was built with: the client folder, the update key and the addresses.</summary>
internal sealed class LauncherEnvironment
{
    private const string PublicKeyResource = "mu-update-pub.pem";
    private const string DefaultLaunch = "Main.exe";
    private const int CleanUpAttempts = 20;
    private static readonly TimeSpan CleanUpInterval = TimeSpan.FromMilliseconds(250);

    private LauncherEnvironment(string exePath, string clientRoot, string? publicKeyPem, LauncherConfig config, string version)
    {
        ExePath = exePath;
        ClientRoot = clientRoot;
        PublicKeyPem = publicKeyPem;
        Config = config;
        Version = version;
    }

    public string ExePath { get; }

    /// <summary>The launcher's folder, which is the client's; the game is started with it as working directory.</summary>
    public string ClientRoot { get; }

    public string? PublicKeyPem { get; }

    public LauncherConfig Config { get; }

    public string Version { get; }

    /// <summary>The program Jogar starts when there is no manifest (a build without an update key).</summary>
    public static string FallbackLaunch => DefaultLaunch;

    public static LauncherEnvironment Load()
    {
        var exePath = Environment.ProcessPath ?? Path.Combine(AppContext.BaseDirectory, "MuLauncher.exe");
        var clientRoot = Path.TrimEndingDirectorySeparator(Path.GetDirectoryName(exePath) ?? AppContext.BaseDirectory);
        var assembly = Assembly.GetExecutingAssembly();
        var config = LauncherConfig.Load(ReadText(Path.Combine(clientRoot, LauncherConfig.FileName)),
            Metadata(assembly, "MuDefaultUpdateUrl"), Metadata(assembly, "MuDefaultSiteUrl"));
        var version = assembly.GetCustomAttribute<AssemblyInformationalVersionAttribute>()?.InformationalVersion ?? "?";
        return new LauncherEnvironment(exePath, clientRoot, ReadPublicKey(assembly), config, version);
    }

    /// <summary>Removes the previous launcher in the background; it may take a moment to close after the restart.</summary>
    public void CleanUpAfterSelfUpdate()
    {
        _ = Task.Run(async () =>
        {
            for (var attempt = 0; attempt < CleanUpAttempts && !SelfUpdate.TryCleanUp(ExePath); attempt++)
            {
                await Task.Delay(CleanUpInterval).ConfigureAwait(false);
            }
        });
    }

    public static string? ReadText(string path)
    {
        try
        {
            return File.Exists(path) ? File.ReadAllText(path) : null;
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            return null;
        }
    }

    private static string? ReadPublicKey(Assembly assembly)
    {
        using var stream = assembly.GetManifestResourceStream(PublicKeyResource);
        if (stream is null)
        {
            return null;
        }

        using var reader = new StreamReader(stream);
        return reader.ReadToEnd();
    }

    private static string? Metadata(Assembly assembly, string key) =>
        assembly.GetCustomAttributes<AssemblyMetadataAttribute>().FirstOrDefault(attribute => attribute.Key == key)?.Value;
}

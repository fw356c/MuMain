using System.Text.Json;

namespace MuLauncher.Core;

/// <summary>Reads manifest.json (after its signature was checked) and rejects anything malformed.</summary>
public static class ManifestParser
{
    private const int Sha256HexLength = 64;

    public static UpdateManifest Parse(ReadOnlySpan<byte> utf8Json)
    {
        JsonDocument document;
        try
        {
            document = JsonDocument.Parse(utf8Json.ToArray());
        }
        catch (JsonException exception)
        {
            throw Invalid("not JSON", exception);
        }

        using (document)
        {
            var root = document.RootElement;
            if (root.ValueKind != JsonValueKind.Object)
            {
                throw Invalid("the root is not an object");
            }

            var version = RequiredString(root, "version");
            var launch = RequiredString(root, "launch");
            if (!ClientPath.IsSafeRelative(launch))
            {
                throw Invalid($"launch is not a relative path: {launch}");
            }

            var launcher = root.TryGetProperty("launcher", out var launcherElement) && launcherElement.ValueKind != JsonValueKind.Null
                ? ParseEntry(launcherElement)
                : null;
            return new UpdateManifest(version, launcher, ParseFiles(root), launch);
        }
    }

    private static List<ManifestEntry> ParseFiles(JsonElement root)
    {
        if (!root.TryGetProperty("files", out var files) || files.ValueKind != JsonValueKind.Array)
        {
            throw Invalid("files is missing");
        }

        var entries = new List<ManifestEntry>();
        var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var element in files.EnumerateArray())
        {
            var entry = ParseEntry(element);
            if (!seen.Add(entry.Path))
            {
                throw Invalid($"listed twice: {entry.Path}");
            }

            entries.Add(entry);
        }

        return entries;
    }

    private static ManifestEntry ParseEntry(JsonElement element)
    {
        if (element.ValueKind != JsonValueKind.Object)
        {
            throw Invalid("an entry is not an object");
        }

        var path = RequiredString(element, "path");
        if (!ClientPath.IsSafeRelative(path))
        {
            throw Invalid($"not a relative path: {path}");
        }

        if (!element.TryGetProperty("size", out var sizeElement) || !sizeElement.TryGetInt64(out var size) || size < 0)
        {
            throw Invalid($"no valid size: {path}");
        }

        var sha256 = RequiredString(element, "sha256").ToLowerInvariant();
        if (sha256.Length != Sha256HexLength || !sha256.All(Uri.IsHexDigit))
        {
            throw Invalid($"no valid sha256: {path}");
        }

        return new ManifestEntry(path, size, sha256);
    }

    private static string RequiredString(JsonElement element, string name)
    {
        if (!element.TryGetProperty(name, out var value) || value.ValueKind != JsonValueKind.String ||
            string.IsNullOrWhiteSpace(value.GetString()))
        {
            throw Invalid($"{name} is missing");
        }

        return value.GetString()!;
    }

    private static UpdateException Invalid(string detail, Exception? inner = null) =>
        new(UpdateFailure.InvalidManifest, detail, inner);
}

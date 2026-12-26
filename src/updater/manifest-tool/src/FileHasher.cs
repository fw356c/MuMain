using System.Security.Cryptography;

namespace MuManifestTool;

/// <summary>SHA-256 of a file as the manifests write it: lowercase hex.</summary>
public static class FileHasher
{
    public static string Sha256Hex(string path)
    {
        using var stream = File.OpenRead(path);
        return Convert.ToHexStringLower(SHA256.HashData(stream));
    }
}

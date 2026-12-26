using System.Security.Cryptography;

namespace MuLauncher.Core;

/// <summary>SHA-256 of files, as lowercase hex (the manifest's form).</summary>
public static class FileHash
{
    public static string ComputeSha256(string path)
    {
        using var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read, bufferSize: 1 << 16, FileOptions.SequentialScan);
        return Convert.ToHexStringLower(SHA256.HashData(stream));
    }
}

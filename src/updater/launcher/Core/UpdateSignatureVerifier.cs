using System.Security.Cryptography;

namespace MuLauncher.Core;

/// <summary>
/// Checks the channel's signatures with the update key's public half: ECDSA P-256 over SHA-256, the signature a
/// base64 DER sequence (what `openssl dgst -sha256 -sign` writes and Java's SHA256withECDSA reads).
/// </summary>
public sealed class UpdateSignatureVerifier : IDisposable
{
    private const int P256KeySize = 256;

    private readonly ECDsa _key;

    private UpdateSignatureVerifier(ECDsa key)
    {
        _key = key;
    }

    /// <summary>The verifier of a SubjectPublicKeyInfo PEM; null when it is missing, the placeholder or not a P-256 key.</summary>
    public static UpdateSignatureVerifier? FromPem(string? pem)
    {
        if (string.IsNullOrWhiteSpace(pem) || !pem.Contains("-----BEGIN PUBLIC KEY-----", StringComparison.Ordinal))
        {
            return null;
        }

        var key = ECDsa.Create();
        try
        {
            key.ImportFromPem(pem);
        }
        catch (Exception exception) when (exception is ArgumentException or CryptographicException)
        {
            key.Dispose();
            return null;
        }

        if (key.KeySize != P256KeySize)
        {
            key.Dispose();
            return null;
        }

        return new UpdateSignatureVerifier(key);
    }

    /// <summary>True when `signatureBase64` (one line of base64, surrounding blanks ignored) signs exactly `data`.</summary>
    public bool Verify(ReadOnlySpan<byte> data, string? signatureBase64)
    {
        if (string.IsNullOrWhiteSpace(signatureBase64))
        {
            return false;
        }

        byte[] signature;
        try
        {
            signature = Convert.FromBase64String(signatureBase64.Trim());
        }
        catch (FormatException)
        {
            return false;
        }

        try
        {
            return _key.VerifyData(data, signature, HashAlgorithmName.SHA256, DSASignatureFormat.Rfc3279DerSequence);
        }
        catch (CryptographicException)
        {
            return false;
        }
    }

    public void Dispose() => _key.Dispose();
}

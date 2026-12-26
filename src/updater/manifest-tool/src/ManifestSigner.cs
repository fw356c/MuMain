using System.Security.Cryptography;

namespace MuManifestTool;

/// <summary>
/// The update channels' signatures: ECDSA P-256 over SHA-256, DER-encoded, base64 on one line. The private key is
/// PKCS#8 PEM, the public key SPKI PEM (src/updater/mu-update-pub.pem).
/// </summary>
public static class ManifestSigner
{
    public const string SignatureExtension = ".sig";

    private const DSASignatureFormat Format = DSASignatureFormat.Rfc3279DerSequence;

    public static string Sign(byte[] content, string privateKeyPem)
    {
        using var key = ImportKey(privateKeyPem);
        return Convert.ToBase64String(key.SignData(content, HashAlgorithmName.SHA256, Format));
    }

    public static bool Verify(byte[] content, string signatureBase64, string publicKeyPem)
    {
        byte[] signature;
        try
        {
            signature = Convert.FromBase64String(signatureBase64.Trim());
        }
        catch (FormatException)
        {
            return false;
        }

        using var key = ImportKey(publicKeyPem);
        return key.VerifyData(content, signature, HashAlgorithmName.SHA256, Format);
    }

    private static ECDsa ImportKey(string pem)
    {
        var key = ECDsa.Create();
        try
        {
            key.ImportFromPem(pem);
        }
        catch (ArgumentException exception)
        {
            key.Dispose();
            throw new CryptographicException(
                "The key isn't a valid PEM key (is src/updater/mu-update-pub.pem still the placeholder?).", exception);
        }

        if (key.KeySize != 256)
        {
            key.Dispose();
            throw new CryptographicException($"The update key must be ECDSA P-256, got a {key.KeySize}-bit key.");
        }

        return key;
    }
}

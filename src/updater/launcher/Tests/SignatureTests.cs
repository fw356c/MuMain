using System.Security.Cryptography;
using System.Text;
using MuLauncher.Core;
using NUnit.Framework;

namespace MuLauncher.Tests;

public class SignatureTests
{
    // Made with the commands of the update channel's contract:
    //   openssl ecparam -name prime256v1 -genkey -noout | openssl pkcs8 -topk8 -nocrypt -out k.pem
    //   openssl ec -in k.pem -pubout -out pub.pem
    //   openssl dgst -sha256 -sign k.pem m.json | base64 -w0
    private const string OpensslPublicKey = """
        -----BEGIN PUBLIC KEY-----
        MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE3EOKvBzKSFf9khc9hkzmb4P4dk9C
        4eY2uM/gXvzxDSDo/N/R8meIUpBbbJzzT6BNtzRIFHgq3jXRkHQurHtytw==
        -----END PUBLIC KEY-----
        """;
    private const string OpensslMessage = """{"version":"0.1.7"}""";
    private const string OpensslSignature = "MEQCIDSU9UoPf3JabPr6oHt+Dr65Ft/glMRsKFayO36mKHhKAiBqjKLMnsQtMRUWfLe8kBm62McMJtDpBnjMMbSUTf7gGw==";

    [Test]
    public void AcceptsAnOpensslSignature()
    {
        using var verifier = UpdateSignatureVerifier.FromPem(OpensslPublicKey)!;

        Assert.That(verifier.Verify(Encoding.UTF8.GetBytes(OpensslMessage), OpensslSignature + "\n"), Is.True);
    }

    [Test]
    public void RejectsChangedData()
    {
        using var verifier = UpdateSignatureVerifier.FromPem(OpensslPublicKey)!;

        Assert.That(verifier.Verify(Encoding.UTF8.GetBytes("""{"version":"0.1.8"}"""), OpensslSignature), Is.False);
    }

    [Test]
    public void RejectsASignatureOfAnotherKey()
    {
        using var other = ECDsa.Create(ECCurve.NamedCurves.nistP256);
        var data = Encoding.UTF8.GetBytes(OpensslMessage);
        var signature = Convert.ToBase64String(other.SignData(data, HashAlgorithmName.SHA256, DSASignatureFormat.Rfc3279DerSequence));
        using var verifier = UpdateSignatureVerifier.FromPem(OpensslPublicKey)!;

        Assert.That(verifier.Verify(data, signature), Is.False);
    }

    [TestCase(null)]
    [TestCase("")]
    [TestCase("not base64 !!")]
    [TestCase("AAAA")]
    public void RejectsMissingOrBrokenSignatures(string? signature)
    {
        using var verifier = UpdateSignatureVerifier.FromPem(OpensslPublicKey)!;

        Assert.That(verifier.Verify(Encoding.UTF8.GetBytes(OpensslMessage), signature), Is.False);
    }

    [TestCase(null)]
    [TestCase("")]
    [TestCase("PLACEHOLDER: the owner generates the update key")]
    [TestCase("-----BEGIN PUBLIC KEY-----\nPLACEHOLDER\n-----END PUBLIC KEY-----\n")]
    public void HasNoVerifierWithoutARealKey(string? pem)
    {
        Assert.That(UpdateSignatureVerifier.FromPem(pem), Is.Null);
    }

    [Test]
    public void HasNoVerifierForAnotherCurve()
    {
        using var p384 = ECDsa.Create(ECCurve.NamedCurves.nistP384);

        Assert.That(UpdateSignatureVerifier.FromPem(p384.ExportSubjectPublicKeyInfoPem()), Is.Null);
    }
}

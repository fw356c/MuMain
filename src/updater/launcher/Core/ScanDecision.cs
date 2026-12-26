namespace MuLauncher.Core;

/// <summary>What a local file needs, from its size alone: the SHA-256 is read only when the size matches.</summary>
public enum ScanDecision
{
    Missing,
    SizeDiffers,
    CompareHash,
}

namespace MuLauncher.Core;

/// <summary>An update that stopped, with the reason and the file or detail it concerns.</summary>
public sealed class UpdateException : Exception
{
    public UpdateException(UpdateFailure failure, string detail, Exception? inner = null)
        : base($"{failure}: {detail}", inner)
    {
        Failure = failure;
        Detail = detail;
    }

    public UpdateFailure Failure { get; }

    public string Detail { get; }
}

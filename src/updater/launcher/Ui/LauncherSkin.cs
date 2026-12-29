using System.Runtime.InteropServices;

namespace MuLauncher.Ui;

/// <summary>
/// The site's pictures, from the launcher-skin folder of the client (<see cref="Core.OptionalPack.LauncherSkin"/> brings
/// them). They are licensed to the server's owner, so they
/// are not in the repository; a missing or broken picture is null and the launcher draws its own look instead.
/// </summary>
internal sealed class LauncherSkin : IDisposable
{
    public const string FolderName = "launcher-skin";
    private const string HeaderFile = "header.jpg";
    private const string LogoFile = "logo.png";
    private const string IconFile = "icon.ico";

    private readonly string _folder;

    private LauncherSkin(string folder)
    {
        _folder = folder;
        Header = LoadPicture(HeaderFile);
        Logo = LoadPicture(LogoFile);
        Icon = LoadIcon();
    }

    /// <summary>The art with the ornamented bar under it, 1370 x 528.</summary>
    public Image? Header { get; }

    /// <summary>The server's logo on a transparent ground, shown instead of its written name.</summary>
    public Image? Logo { get; }

    /// <summary>The icon of the window and the taskbar.</summary>
    public Icon? Icon { get; }

    public static LauncherSkin Load(string clientRoot) => new(Path.Combine(clientRoot, FolderName));

    public Image? LoadPicture(string fileName)
    {
        try
        {
            // A copy: Image.FromFile would keep the file locked, and the launcher could not update it.
            using var stream = new MemoryStream(File.ReadAllBytes(Path.Combine(_folder, fileName)));
            using var picture = Image.FromStream(stream);
            return new Bitmap(picture);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or ArgumentException or ExternalException or OutOfMemoryException)
        {
            return null;
        }
    }

    public void Dispose()
    {
        Header?.Dispose();
        Logo?.Dispose();
        Icon?.Dispose();
    }

    private Icon? LoadIcon()
    {
        try
        {
            using var stream = new MemoryStream(File.ReadAllBytes(Path.Combine(_folder, IconFile)));
            return new Icon(stream);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException or ArgumentException or ExternalException)
        {
            return null;
        }
    }
}

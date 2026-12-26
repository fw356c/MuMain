using System.Text;

namespace MuLauncher.Core;

/// <summary>
/// Reads and writes an INI file byte for byte: UTF-16 or UTF-8 with their byte-order marks as they were, anything
/// else as Latin-1 (every byte one character), so text the launcher doesn't change comes back unchanged.
/// </summary>
public sealed class ConfigFileText
{
    private static readonly Encoding Latin1 = Encoding.Latin1;

    private ConfigFileText(string text, Encoding encoding)
    {
        Text = text;
        Encoding = encoding;
    }

    public string Text { get; }

    public Encoding Encoding { get; }

    public static ConfigFileText Decode(byte[] bytes)
    {
        var encoding = DetectEncoding(bytes);
        var preamble = encoding.GetPreamble().Length;
        return new ConfigFileText(encoding.GetString(bytes, preamble, bytes.Length - preamble), encoding);
    }

    public static byte[] Encode(string text, Encoding encoding) => [.. encoding.GetPreamble(), .. encoding.GetBytes(text)];

    private static Encoding DetectEncoding(byte[] bytes)
    {
        if (bytes.Length >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE)
        {
            return new UnicodeEncoding(bigEndian: false, byteOrderMark: true);
        }

        if (bytes.Length >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF)
        {
            return new UTF8Encoding(encoderShouldEmitUTF8Identifier: true);
        }

        return Latin1;
    }
}

namespace MuManifestTool;

/// <summary>The arguments after the command: positionals, then "--name value" options.</summary>
public sealed class CommandLine
{
    private const string OptionPrefix = "--";

    private readonly Dictionary<string, string> _options = new(StringComparer.Ordinal);

    private CommandLine()
    {
    }

    public List<string> Positionals { get; } = [];

    public static CommandLine Parse(IEnumerable<string> arguments)
    {
        var commandLine = new CommandLine();
        using var enumerator = arguments.GetEnumerator();
        while (enumerator.MoveNext())
        {
            var argument = enumerator.Current;
            if (!argument.StartsWith(OptionPrefix, StringComparison.Ordinal))
            {
                commandLine.Positionals.Add(argument);
                continue;
            }

            var name = argument[OptionPrefix.Length..];
            if (!enumerator.MoveNext())
            {
                throw new UsageException($"Option --{name} needs a value.");
            }

            commandLine._options[name] = enumerator.Current;
        }

        return commandLine;
    }

    public void RequirePositionals(int count)
    {
        if (Positionals.Count != count)
        {
            throw new UsageException($"Expected {count} paths, got {Positionals.Count}.");
        }
    }

    public string Require(string name)
    {
        var value = Optional(name);
        if (string.IsNullOrWhiteSpace(value))
        {
            throw new UsageException($"Option --{name} is required.");
        }

        return value;
    }

    public string? Optional(string name) => _options.GetValueOrDefault(name);
}

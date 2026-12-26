namespace MuManifestTool.Tests;

/// <summary>Runs every test of <see cref="ManifestToolTests"/>; exit code 1 when one fails.</summary>
public static class TestRunner
{
    public static int Main()
    {
        var failures = 0;
        foreach (var (name, test) in ManifestToolTests.All())
        {
            try
            {
                test();
                Console.WriteLine($"PASS {name}");
            }
            catch (Exception exception)
            {
                failures++;
                Console.WriteLine($"FAIL {name}: {exception.Message}");
            }
        }

        Console.WriteLine(failures == 0 ? "All tests passed." : $"{failures} test(s) failed.");
        return failures == 0 ? 0 : 1;
    }
}

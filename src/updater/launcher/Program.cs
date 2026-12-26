namespace MuLauncher;

internal static class Program
{
    [STAThread]
    private static void Main(string[] args)
    {
        ApplicationConfiguration.Initialize();
        var environment = LauncherEnvironment.Load();
        environment.CleanUpAfterSelfUpdate();
        Application.Run(new MainForm(environment, args));
    }
}

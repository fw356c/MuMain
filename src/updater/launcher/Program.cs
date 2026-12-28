namespace MuLauncher;

internal static class Program
{
    [STAThread]
    private static void Main(string[] args)
    {
        ApplicationConfiguration.Initialize();
        Application.SetUnhandledExceptionMode(UnhandledExceptionMode.CatchException);
        var environment = LauncherEnvironment.Load();
        environment.CleanUpAfterSelfUpdate();
        var window = new MainForm(environment, args);
        // Without a handler players would get .NET's own error window, in English.
        Application.ThreadException += (_, e) => window.OnUnexpectedError(e.Exception);
        Application.Run(window);
    }
}

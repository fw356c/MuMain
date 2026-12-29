using MuLauncher.Core;
using MuLauncher.Ui;

namespace MuLauncher;

internal static class Program
{
    // A launcher that is just closing (Jogar was clicked) gets this long, and one that replaced itself longer.
    private static readonly TimeSpan ClosingTime = TimeSpan.FromSeconds(1);
    private static readonly TimeSpan SelfUpdateClosingTime = TimeSpan.FromSeconds(15);

    [STAThread]
    private static void Main(string[] args)
    {
        ApplicationConfiguration.Initialize();
        Application.SetUnhandledExceptionMode(UnhandledExceptionMode.CatchException);
        var environment = LauncherEnvironment.Load();
        var afterSelfUpdate = args.Contains(SelfUpdate.RestartedArgument);
        using var instance = SingleInstance.TryAcquire(environment.ClientRoot, afterSelfUpdate ? SelfUpdateClosingTime : ClosingTime);
        // After a self-update it goes on in any case: nobody would open the new launcher otherwise.
        if (instance is null && !afterSelfUpdate)
        {
            ShowRunningLauncher(environment);
            return;
        }

        environment.CleanUpAfterSelfUpdate();
        var window = new MainForm(environment, args);
        // Without a handler players would get .NET's own error window, in English.
        Application.ThreadException += (_, e) => window.OnUnexpectedError(e.Exception);
        Application.Run(window);
    }

    private static void ShowRunningLauncher(LauncherEnvironment environment)
    {
        if (!RunningLauncher.BringToFront(environment.ExePath))
        {
            MessageBox.Show("O launcher já está aberto.", LauncherTheme.WindowTitle, MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
    }
}

using System.Diagnostics;
using MuLauncher.Core;
using MuLauncher.Ui;

namespace MuLauncher;

/// <summary>
/// The launcher's window: updates the client as soon as it opens and unlocks Jogar only when everything matches the
/// signed manifest (mandatory update). A build without a real update key cannot update and says so; Jogar then opens
/// the client as it is.
/// </summary>
internal sealed class MainForm : Form
{
    private const int WindowWidth = 720;
    private const int WindowHeight = 420;
    private const int EdgeMargin = 40;
    private const int ProgressTop = 268;
    private const int ButtonTop = 330;
    private const int ButtonHeight = 40;
    private const int FooterTop = 384;
    private static readonly TimeSpan ProgressInterval = TimeSpan.FromMilliseconds(200);
    private const double SpeedSmoothing = 0.3;

    private readonly LauncherEnvironment _environment;
    private readonly string[] _args;
    private readonly Label _status = NewLabel(LauncherTheme.BodyFont(10.5f, FontStyle.Bold), LauncherTheme.Text);
    private readonly Label _file = NewLabel(LauncherTheme.BodyFont(8.5f), LauncherTheme.TextDim);
    private readonly Label _transfer = NewLabel(LauncherTheme.BodyFont(8.5f), LauncherTheme.TextDim, ContentAlignment.MiddleRight);
    private readonly Label _footer = NewLabel(LauncherTheme.BodyFont(8f), LauncherTheme.TextDim, ContentAlignment.MiddleCenter);
    private readonly GoldProgressBar _progressBar = new();
    private readonly GoldButton _play = new() { Text = "Jogar", Primary = true, Enabled = false };
    private readonly GoldButton _options = new() { Text = "Opções" };
    private readonly GoldButton _site = new() { Text = "Site" };
    private readonly GoldButton _exit = new() { Text = "Sair" };
    private readonly System.Windows.Forms.Timer _progressTimer = new() { Interval = (int)ProgressInterval.TotalMilliseconds };
    private readonly CancellationTokenSource _closing = new();
    private readonly Font _titleFont = LauncherTheme.TitleFont(34f);
    private readonly Font _subtitleFont = LauncherTheme.TitleFont(13f);

    private UpdateSession? _session;
    private SoundPackSession? _sounds;
    private string _launch = LauncherEnvironment.FallbackLaunch;
    private bool _retryMode;
    private long _lastBytes;
    private double _speed;

    public MainForm(LauncherEnvironment environment, string[] args)
    {
        _environment = environment;
        _args = args;
        BuildWindow();
        _progressTimer.Tick += (_, _) => ShowProgress();
        _play.Click += async (_, _) => await OnPlayClickedAsync();
        _options.Click += (_, _) => OpenOptions();
        _site.Click += (_, _) => OpenSite();
        _exit.Click += (_, _) => Close();
        Shown += async (_, _) => await UpdateAsync();
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        LauncherTheme.PaintWindowBackground(e.Graphics, ClientRectangle);
        var titleBounds = new Rectangle(0, 44, ClientSize.Width, 64);
        LauncherTheme.DrawEmbossedText(e.Graphics, "MU ONLINE", _titleFont, titleBounds, LauncherTheme.Gold);
        LauncherTheme.PaintOrnamentLine(e.Graphics, ClientSize.Width / 2, 118, 200);
        var subtitleBounds = new Rectangle(0, 128, ClientSize.Width, 28);
        LauncherTheme.DrawEmbossedText(e.Graphics, "Season 2", _subtitleFont, subtitleBounds, LauncherTheme.GoldLight);
    }

    protected override void OnFormClosed(FormClosedEventArgs e)
    {
        _closing.Cancel();
        _progressTimer.Dispose();
        _titleFont.Dispose();
        _subtitleFont.Dispose();
        base.OnFormClosed(e);
    }

    private void BuildWindow()
    {
        Text = "MU Online — Launcher";
        ClientSize = new Size(WindowWidth, WindowHeight);
        FormBorderStyle = FormBorderStyle.FixedSingle;
        MaximizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = LauncherTheme.StoneDark;
        DoubleBuffered = true;
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96f, 96f);

        var width = WindowWidth - 2 * EdgeMargin;
        Place(_status, EdgeMargin, ProgressTop - 50, width, 24);
        Place(_file, EdgeMargin, ProgressTop - 24, width * 3 / 5, 20);
        Place(_transfer, EdgeMargin + width * 3 / 5, ProgressTop - 24, width * 2 / 5, 20);
        Place(_progressBar, EdgeMargin, ProgressTop, width, 16);
        Place(_options, EdgeMargin, ButtonTop, 110, ButtonHeight);
        Place(_site, EdgeMargin + 120, ButtonTop, 110, ButtonHeight);
        Place(_exit, EdgeMargin + 240, ButtonTop, 110, ButtonHeight);
        Place(_play, WindowWidth - EdgeMargin - 180, ButtonTop, 180, ButtonHeight);
        Place(_footer, EdgeMargin, FooterTop, width, 20);
        _site.Enabled = _environment.Config.SiteUrl is not null;
        AcceptButton = _play;
        ShowFooter(null);
    }

    private void Place(Control control, int x, int y, int width, int height)
    {
        control.SetBounds(x, y, width, height);
        Controls.Add(control);
    }

    private static Label NewLabel(Font font, Color color, ContentAlignment alignment = ContentAlignment.MiddleLeft) => new()
    {
        Font = font,
        ForeColor = color,
        BackColor = Color.Transparent,
        TextAlign = alignment,
        AutoEllipsis = true,
    };

    private async Task UpdateAsync()
    {
        SetRetryMode(false);
        _play.Enabled = false;
        using var verifier = UpdateSignatureVerifier.FromPem(_environment.PublicKeyPem);
        if (verifier is null)
        {
            ShowUnconfigured();
            return;
        }

        if (_environment.Config.UpdateUrl is not { } updateUrl)
        {
            ShowFailure("Endereço de atualização não configurado (launcher.ini). Baixe o cliente completo de novo.", retry: false);
            return;
        }

        await RunSessionAsync(verifier, updateUrl);
    }

    private async Task RunSessionAsync(UpdateSignatureVerifier verifier, Uri updateUrl)
    {
        using var http = new HttpClient { Timeout = Timeout.InfiniteTimeSpan };
        var afterSelfUpdate = _args.Contains(SelfUpdate.RestartedArgument);
        _session = new UpdateSession(http, updateUrl, verifier, _environment.ClientRoot, _environment.ExePath, new UpdateProgress());
        _lastBytes = 0;
        _speed = 0;
        _progressTimer.Start();
        try
        {
            var result = await _session.RunAsync(afterSelfUpdate, _closing.Token);
            _progressTimer.Stop();
            OnUpdateFinished(result);
            if (!result.LauncherReplaced)
            {
                await UpdateSoundsAsync(http, verifier, updateUrl);
            }
        }
        catch (UpdateException exception)
        {
            _progressTimer.Stop();
            LauncherLog.Write(_environment.ClientRoot, $"Update failed: {exception.Message} {exception.InnerException?.Message}");
            ShowFailure(FailureMessages.For(exception.Failure), retry: true);
        }
        catch (OperationCanceledException) when (_closing.IsCancellationRequested)
        {
        }
        finally
        {
            _session = null;
        }
    }

    // The game is ready before its sounds: Jogar stays unlocked, and what is missing comes with the next start.
    private async Task UpdateSoundsAsync(HttpClient http, UpdateSignatureVerifier verifier, Uri updateUrl)
    {
        _session = null;
        _sounds = new SoundPackSession(http, updateUrl, verifier, _environment.ClientRoot, new UpdateProgress());
        _lastBytes = 0;
        _speed = 0;
        _progressTimer.Start();
        try
        {
            await _sounds.RunAsync(_closing.Token);
        }
        catch (UpdateException exception)
        {
            LauncherLog.Write(_environment.ClientRoot, $"Sounds not updated: {exception.Message} {exception.InnerException?.Message}");
        }
        finally
        {
            _progressTimer.Stop();
            _sounds = null;
        }

        ShowReady();
    }

    private void ShowReady()
    {
        _progressBar.Fraction = 1;
        _file.Text = string.Empty;
        _transfer.Text = string.Empty;
        SetStatus("Tudo pronto. Bom jogo!", LauncherTheme.Success);
    }

    private void OnUpdateFinished(UpdateResult result)
    {
        if (result.LauncherReplaced)
        {
            RestartLauncher();
            return;
        }

        foreach (var skipped in result.SkippedFiles)
        {
            LauncherLog.Write(_environment.ClientRoot, $"Manifest lists a player file, left alone: {skipped}");
        }

        _launch = result.Manifest.Launch;
        ShowReady();
        ShowFooter(result.Manifest.Version);
        _play.Enabled = true;
        _play.Focus();
    }

    private void ShowUnconfigured()
    {
        SetStatus("Atualização não configurada nesta versão do launcher (sem chave pública). Jogar abre o cliente como está.", LauncherTheme.Warning);
        LauncherLog.Write(_environment.ClientRoot, "No update key embedded: updates are off (developer build).");
        _play.Enabled = true;
    }

    private void ShowFailure(string message, bool retry)
    {
        SetStatus(message, LauncherTheme.Error);
        _file.Text = string.Empty;
        _transfer.Text = string.Empty;
        SetRetryMode(retry);
    }

    private void SetRetryMode(bool retry)
    {
        _retryMode = retry;
        _play.Text = retry ? "Tentar de novo" : "Jogar";
        _play.Enabled = retry;
    }

    private void SetStatus(string text, Color color)
    {
        _status.Text = text;
        _status.ForeColor = color;
    }

    private void ShowFooter(string? serverVersion)
    {
        var installed = InstalledVersion.Read(_environment.ClientRoot) ?? "—";
        _footer.Text = $"Versão instalada: {installed}    ·    Servidor: {serverVersion ?? "—"}    ·    Launcher {_environment.Version}";
    }

    private void ShowProgress()
    {
        if (_sounds is { Phase: UpdatePhase.Downloading, Progress: { TotalFiles: > 0 } sounds })
        {
            SetStatus($"Baixando sons e músicas: {sounds.DoneFiles} de {sounds.TotalFiles}. Já pode jogar; o resto baixa na próxima vez.", LauncherTheme.Success);
            ShowTransfer(sounds);
            return;
        }

        if (_session is not { } session)
        {
            return;
        }

        var progress = session.Progress;
        switch (session.Phase)
        {
            case UpdatePhase.FetchingManifest:
                SetStatus("Procurando atualizações...", LauncherTheme.Text);
                break;
            case UpdatePhase.UpdatingLauncher:
                SetStatus("Atualizando o launcher...", LauncherTheme.Text);
                ShowTransfer(progress);
                break;
            case UpdatePhase.Scanning:
                SetStatus("Verificando os arquivos do jogo...", LauncherTheme.Text);
                _file.Text = progress.CurrentFile;
                _transfer.Text = $"{progress.DoneFiles} de {progress.TotalFiles}";
                _progressBar.Fraction = progress.TotalFiles == 0 ? 0 : (double)progress.DoneFiles / progress.TotalFiles;
                break;
            case UpdatePhase.Downloading:
                SetStatus($"Baixando atualização: arquivo {progress.DoneFiles} de {progress.TotalFiles}", LauncherTheme.Text);
                ShowTransfer(progress);
                break;
        }
    }

    private void ShowTransfer(UpdateProgress progress)
    {
        var done = progress.DoneBytes;
        var instant = Math.Max(0, done - _lastBytes) / ProgressInterval.TotalSeconds;
        _speed = _speed == 0 ? instant : _speed + SpeedSmoothing * (instant - _speed);
        _lastBytes = done;
        var remaining = Math.Max(0, progress.TotalBytes - done);
        _file.Text = progress.CurrentFile;
        _transfer.Text = $"Faltam {ByteFormat.Size(remaining)}  ·  {ByteFormat.Speed(_speed)}";
        _progressBar.Fraction = progress.TotalBytes == 0 ? 0 : (double)done / progress.TotalBytes;
    }

    private async Task OnPlayClickedAsync()
    {
        if (_retryMode)
        {
            await UpdateAsync();
            return;
        }

        StartGame();
    }

    private void StartGame()
    {
        string program;
        try
        {
            program = ClientPath.Resolve(_environment.ClientRoot, _launch);
        }
        catch (ArgumentException)
        {
            ShowFailure($"Caminho do jogo inválido: {_launch}", retry: false);
            return;
        }

        if (!File.Exists(program))
        {
            ShowFailure($"{_launch} não foi encontrado na pasta do jogo.", retry: true);
            return;
        }

        // The game names its settings folder after its working directory (see UserFolderLocator): the client folder.
        Process.Start(new ProcessStartInfo(program) { WorkingDirectory = _environment.ClientRoot, UseShellExecute = false });
        Close();
    }

    private void RestartLauncher()
    {
        SetStatus("Launcher atualizado. Reiniciando...", LauncherTheme.Success);
        var start = new ProcessStartInfo(_environment.ExePath) { WorkingDirectory = _environment.ClientRoot, UseShellExecute = false };
        foreach (var arg in _args.Where(arg => arg != SelfUpdate.RestartedArgument))
        {
            start.ArgumentList.Add(arg);
        }

        start.ArgumentList.Add(SelfUpdate.RestartedArgument);
        Process.Start(start);
        Close();
    }

    private void OpenOptions()
    {
        try
        {
            using var options = new OptionsForm(_environment.ClientRoot);
            options.ShowDialog(this);
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            MessageBox.Show(this, $"Não foi possível abrir as opções do jogo:\n{exception.Message}", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }

    private void OpenSite()
    {
        if (_environment.Config.SiteUrl is { } site)
        {
            Process.Start(new ProcessStartInfo(site.AbsoluteUri) { UseShellExecute = true });
        }
    }
}

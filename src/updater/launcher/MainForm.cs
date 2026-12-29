using System.Diagnostics;
using MuLauncher.Core;
using MuLauncher.Ui;
using MuLauncher.Ui.Scene;

namespace MuLauncher;

/// <summary>
/// The launcher's window: updates the client as soon as it opens and unlocks Jogar only when everything matches the
/// signed manifest (mandatory update). A build without a real update key cannot update and says so; Jogar then opens
/// the client as it is.
/// </summary>
internal sealed class MainForm : ThemeForm
{
    private const float PlayFontSize = 18f;
    private const float RetryFontSize = 14f;
    private const string TextPlay = "JOGAR";
    private const string TextWaiting = "AGUARDE";
    private const string TextRetry = "TENTAR DE NOVO";
    private const int WindowWidth = 960;
    private const int WindowHeight = 510;
    private const int EdgeMargin = 32;
    private const int ActionWidth = 240;
    private const int ColumnGap = 40;
    private const int StatusTop = 344;
    private const int TransferTop = 390;
    private const int ProgressTop = 416;
    private const int ProgressHeight = 10;
    private const int PlayHeight = 64;
    private const int SecondaryTop = 420;
    private const int SecondaryHeight = 36;
    private const int SecondaryGap = 8;
    private const int FooterTop = 474;
    // Milliseconds between frames: the big moments, the usual, and while the player is in another window.
    private const int SwiftInterval = 15;
    private const int CalmInterval = 30;
    private const int BackgroundInterval = 100;
    // After a pause (a busy machine, a restored window) the scene goes on instead of jumping.
    private const double LongestStep = 0.12;
    // The art while the launcher looks for an update; a download takes it from here to fully lit.
    private const double CheckingLight = 0.25;
    private const double BarGleamTime = 1.6;
    private const double PlayGleamTime = 3.4;
    private const int WindowButtonSize = 32;
    private static readonly TimeSpan ProgressInterval = TimeSpan.FromMilliseconds(200);
    private const double SpeedSmoothing = 0.3;

    private readonly LauncherEnvironment _environment;
    private LauncherSkin _skin;
    private readonly System.Windows.Forms.Timer _animation = new() { Interval = SwiftInterval };
    private readonly Stopwatch _animationClock = new();
    private readonly bool _animated = MotionPreference.Allowed;
    private HeroScene? _scene;
    private double _playTime;
    private bool _leaving;
    private readonly string[] _args;
    private readonly Label _status = NewLabel(LauncherTheme.BodyFont(11f, FontStyle.Bold), LauncherTheme.Text);
    private readonly Label _file = NewLabel(LauncherTheme.BodyFont(9f), LauncherTheme.TextDim);
    private readonly Label _transfer = NewLabel(LauncherTheme.BodyFont(9f), LauncherTheme.TextDim, ContentAlignment.MiddleRight);
    private readonly Label _footer = NewLabel(LauncherTheme.BodyFont(9f), LauncherTheme.TextDim);
    private readonly ThemeProgressBar _progressBar = new();
    private readonly ThemeButton _play = new() { Primary = true, Enabled = false, Font = LauncherTheme.TitleFont(PlayFontSize) };
    private readonly ThemeButton _options = new() { Text = "Opções" };
    private readonly ThemeButton _site = new() { Text = "Site" };
    private readonly WindowButton _minimize = new(closes: false);
    private readonly WindowButton _close = new(closes: true);
    private readonly System.Windows.Forms.Timer _progressTimer = new() { Interval = (int)ProgressInterval.TotalMilliseconds };
    private readonly CancellationTokenSource _closing = new();

    private UpdateSession? _session;
    private OptionalPackSession? _sounds;
    private string _launch = LauncherEnvironment.FallbackLaunch;
    private bool _retryMode;
    private long _lastBytes;
    private double _speed;

    public MainForm(LauncherEnvironment environment, string[] args)
    {
        _environment = environment;
        _args = args;
        _skin = LauncherSkin.Load(environment.ClientRoot);
        BuildWindow();
        _progressTimer.Tick += (_, _) => ShowProgress();
        _play.Click += async (_, _) => await OnPlayClickedAsync();
        _options.Click += (_, _) => OpenOptions();
        _minimize.Click += (_, _) => WindowState = FormWindowState.Minimized;
        _close.Click += (_, _) => Close();
        _site.Click += (_, _) => OpenSite();
        _animation.Tick += (_, _) => Animate();
        Shown += async (_, _) =>
        {
            StartScene();
            await UpdateAsync();
        };
    }

    /// <summary>
    /// An error nobody handled goes to the log. The scene stops, since its drawing may be the cause; an update that
    /// goes on is left alone, and one that ended by the error can be tried again.
    /// </summary>
    public void OnUnexpectedError(Exception exception)
    {
        LauncherLog.Write(_environment.ClientRoot, $"Unexpected error: {exception}");
        _animation.Stop();
        if (_leaving)
        {
            Close();
            return;
        }

        if (_session is null && !_play.Enabled)
        {
            ShowFailure("Erro inesperado. Tente de novo; se continuar, avise a equipe do servidor.", retry: true);
        }
    }

    protected override int DragHeight => HeroScene.LivingHeight;

    protected override void OnPaint(PaintEventArgs e)
    {
        if (_scene is not null)
        {
            e.Graphics.DrawImageUnscaled(_scene.Picture, 0, 0);
        }

        LauncherTheme.PaintFootGlow(e.Graphics, ClientRectangle, LogicalToDeviceUnits(22));
        using var line = new Pen(LauncherTheme.Line);
        e.Graphics.DrawRectangle(line, 0, 0, Width - 1, Height - 1);
    }

    protected override void OnDpiChanged(DpiChangedEventArgs e)
    {
        base.OnDpiChanged(e);
        if (_leaving)
        {
            // A new scene wouldn't know that the launcher is closing.
            return;
        }

        BuildScene();
        Invalidate(true);
    }

    protected override void OnFormClosed(FormClosedEventArgs e)
    {
        _closing.Cancel();
        _progressTimer.Dispose();
        _animation.Dispose();
        _scene?.Dispose();
        _scene = null;
        _skin.Dispose();
        base.OnFormClosed(e);
    }

    private void BuildWindow()
    {
        Text = LauncherTheme.WindowTitle;
        ClientSize = new Size(WindowWidth, WindowHeight);
        StartPosition = FormStartPosition.CenterScreen;
        Icon = _skin.Icon ?? LoadIcon(_environment.ExePath);

        const int ActionLeft = WindowWidth - EdgeMargin - ActionWidth;
        const int TextWidth = ActionLeft - ColumnGap - EdgeMargin;
        Place(_play, ActionLeft, StatusTop, ActionWidth, PlayHeight);
        PlaceSecondaryButtons(ActionLeft);
        Place(_minimize, WindowWidth - 2 * WindowButtonSize - 12, 12, WindowButtonSize, WindowButtonSize);
        Place(_close, WindowWidth - WindowButtonSize - 12, 12, WindowButtonSize, WindowButtonSize);
        // Two lines: the longest messages are cut off in one.
        Place(_status, EdgeMargin, StatusTop, TextWidth, 42);
        Place(_file, EdgeMargin, TransferTop, TextWidth / 2, 22);
        Place(_transfer, EdgeMargin + TextWidth / 2, TransferTop, TextWidth / 2, 22);
        Place(_progressBar, EdgeMargin, ProgressTop, TextWidth, ProgressHeight);
        Place(_footer, EdgeMargin, FooterTop, WindowWidth - 2 * EdgeMargin, 20);
        AcceptButton = _play;
        ShowFooter(null);
    }

    // No icon from a program on a network share: the window then keeps the default one.
    private static Icon? LoadIcon(string exePath)
    {
        try
        {
            return Icon.ExtractAssociatedIcon(exePath);
        }
        catch (Exception exception) when (exception is ArgumentException or IOException)
        {
            return null;
        }
    }

    // Opções takes the whole row when there is no site to open.
    private void PlaceSecondaryButtons(int left)
    {
        if (_environment.Config.SiteUrl is null)
        {
            Place(_options, left, SecondaryTop, ActionWidth, SecondaryHeight);
            return;
        }

        const int Half = (ActionWidth - SecondaryGap) / 2;
        Place(_site, left, SecondaryTop, Half, SecondaryHeight);
        Place(_options, left + Half + SecondaryGap, SecondaryTop, Half, SecondaryHeight);
    }

    private void BuildScene()
    {
        var previous = _scene;
        _scene = new HeroScene(_skin.Header, _skin.Logo, LauncherTheme.ServerName.ToUpperInvariant(), DeviceDpi / 96.0) { Light = previous?.Light ?? 0 };
        previous?.Dispose();
        _scene.ShowStill();
    }

    private void StartScene()
    {
        _scene?.Dispose();
        _scene = new HeroScene(_skin.Header, _skin.Logo, LauncherTheme.ServerName.ToUpperInvariant(), DeviceDpi / 96.0);
        Invalidate(true);
        if (!_animated)
        {
            _scene.ShowStill();
            return;
        }

        _animationClock.Restart();
        _animation.Start();
    }

    private void Animate()
    {
        var seconds = Math.Min(LongestStep, _animationClock.Elapsed.TotalSeconds);
        _animationClock.Restart();
        if (WindowState != FormWindowState.Minimized)
        {
            Advance(seconds);
        }
        else if (_leaving)
        {
            Close();
            return;
        }

        SetFrameRate();
    }

    private void SetFrameRate()
    {
        var calm = ActiveForm is null ? BackgroundInterval : CalmInterval;
        var interval = _scene is { IsInFullSwing: true } ? SwiftInterval : calm;
        if (_animation.Interval != interval)
        {
            _animation.Interval = interval;
        }
    }

    private void Advance(double seconds)
    {
        if (_scene is not { } scene)
        {
            return;
        }

        var pointer = PointToClient(Cursor.Position);
        scene.Pointer = ClientRectangle.Contains(pointer) ? 2.0 * pointer.X / Width - 1 : 0;
        scene.Advance(seconds);
        Invalidate(Scaled(0, 0, WindowWidth, HeroScene.LivingHeight));
        AdvanceControls(seconds);
        if (_leaving && scene.HasLeft)
        {
            Close();
        }
    }

    private void AdvanceControls(double seconds)
    {
        var receiving = _progressBar.Visible && _progressBar.Fraction is > 0 and < 1;
        if (receiving)
        {
            _progressBar.Gleam = (Math.Max(0, _progressBar.Gleam) + seconds / BarGleamTime) % 1;
            _progressBar.Invalidate();
        }
        else if (_progressBar.Gleam >= 0)
        {
            _progressBar.Gleam = -1;
            _progressBar.Invalidate();
        }

        if (!_play.Enabled)
        {
            return;
        }

        _playTime += seconds;
        _play.Glow = 0.5 - 0.5 * Math.Cos(_playTime * Math.PI * 2 / PlayGleamTime);
        _play.Gleam = _playTime / PlayGleamTime * 2 % 2;
        _play.Invalidate();
    }

    // How far the art is lit; without animations it changes at once.
    private void SetSceneLight(double light)
    {
        if (_scene is not { } scene || scene.Light == light)
        {
            return;
        }

        scene.Light = light;
        if (!_animated)
        {
            scene.ShowStill();
            Invalidate();
        }
    }

    private void IgniteScene()
    {
        SetSceneLight(1);
        if (_animated)
        {
            _scene?.Ignite();
        }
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
        _progressBar.Fraction = 0;
        SetSceneLight(CheckingLight);
        _progressBar.Visible = true;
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
                await UpdateSkinAsync(http, verifier, updateUrl);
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

    // Without a word to the player: it is small, and the launcher looks complete without it.
    private async Task UpdateSkinAsync(HttpClient http, UpdateSignatureVerifier verifier, Uri updateUrl)
    {
        try
        {
            var pack = new OptionalPackSession(http, OptionalPack.LauncherSkin, updateUrl, verifier, _environment.ClientRoot, new UpdateProgress());
            if (await pack.RunAsync(_closing.Token))
            {
                ShowNewSkin();
            }
        }
        catch (UpdateException exception)
        {
            LauncherLog.Write(_environment.ClientRoot, $"Pictures not updated: {exception.Message} {exception.InnerException?.Message}");
        }
    }

    // The flash of a finished update covers the change of picture.
    private void ShowNewSkin()
    {
        if (_leaving)
        {
            return;
        }

        var previous = _skin;
        _skin = LauncherSkin.Load(_environment.ClientRoot);
        Icon = _skin.Icon ?? LoadIcon(_environment.ExePath);
        previous.Dispose();
        BuildScene();
        IgniteScene();
        Invalidate();
    }

    // The game is ready before its sounds: Jogar stays unlocked, and what is missing comes with the next start.
    private async Task UpdateSoundsAsync(HttpClient http, UpdateSignatureVerifier verifier, Uri updateUrl)
    {
        _session = null;
        _sounds = new OptionalPackSession(http, OptionalPack.Sounds, updateUrl, verifier, _environment.ClientRoot, new UpdateProgress());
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
        UnlockPlay();
        _play.Focus();
    }

    private void ShowUnconfigured()
    {
        _progressBar.Visible = false;
        SetStatus("Atualização não configurada nesta versão do launcher (sem chave pública). Jogar abre o cliente como está.", LauncherTheme.Warning);
        LauncherLog.Write(_environment.ClientRoot, "No update key embedded: updates are off (developer build).");
        UnlockPlay();
    }

    private void ShowFailure(string message, bool retry)
    {
        SetStatus(message, LauncherTheme.Error);
        SetSceneLight(0);
        _progressBar.Visible = false;
        _file.Text = string.Empty;
        _transfer.Text = string.Empty;
        SetRetryMode(retry);
        if (!retry)
        {
            // Nothing is under way that "wait" could refer to.
            _play.Text = TextPlay;
        }
    }

    private void SetRetryMode(bool retry)
    {
        _retryMode = retry;
        _play.Text = retry ? TextRetry : TextWaiting;
        SetPlayFontSize(retry ? RetryFontSize : PlayFontSize);
        _play.Enabled = retry;
    }

    private void SetPlayFontSize(float size)
    {
        if (_play.Font.SizeInPoints == size)
        {
            return;
        }

        var previous = _play.Font;
        _play.Font = LauncherTheme.TitleFont(size);
        previous.Dispose();
    }

    private void UnlockPlay()
    {
        _playTime = 0;
        IgniteScene();
        SetPlayFontSize(PlayFontSize);
        _play.Text = TextPlay;
        _play.Enabled = true;
    }

    private void SetStatus(string text, Color color)
    {
        _status.Text = text;
        _status.ForeColor = color;
    }

    private void ShowFooter(string? serverVersion)
    {
        var installed = InstalledVersion.Read(_environment.ClientRoot) ?? "ainda não instalada";
        _footer.Text = serverVersion is null || serverVersion == installed
            ? $"Versão {installed}. Launcher {_environment.Version}."
            : $"Versão {installed}, servidor em {serverVersion}. Launcher {_environment.Version}.";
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
                SetSceneLight(CheckingLight + (1 - CheckingLight) * _progressBar.Fraction);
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
        _transfer.Text = $"{done / (double)Math.Max(1, progress.TotalBytes):0%}, faltam {ByteFormat.Size(remaining)} ({ByteFormat.Speed(_speed)})";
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
        CloseInLight();
    }

    // The game is already starting; the flash only covers the moment until its window comes.
    private void CloseInLight()
    {
        // The animation also stands still after an unexpected error, and then nothing would close the window.
        if (!_animation.Enabled || _scene is null)
        {
            Close();
            return;
        }

        _leaving = true;
        _play.Enabled = false;
        _scene.Leave();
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

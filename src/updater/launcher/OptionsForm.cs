using MuLauncher.Core;
using MuLauncher.Ui;

namespace MuLauncher;

/// <summary>
/// The game's own options (screen, sound, graphics, performance, language), edited in the config.ini the game reads,
/// in the player's folder (see <see cref="UserFolderLocator"/>). Every other line of the file stays as it is; login,
/// saved password and server keys are never shown or written. "Padrão" puts back the shipped defaults.
/// </summary>
internal sealed class OptionsForm : Form
{
    private const int WindowWidth = 660;
    private const int WindowHeight = 480;
    private const int GroupColumnWidth = 150;
    private const int EdgePadding = 20;
    private const int BottomBarHeight = 64;
    private const string DefaultsFileName = UserFolderLocator.DefaultsFile;

    private readonly string? _defaultsText;
    private readonly GameSettingsStore _store;
    private readonly Dictionary<GameSetting, SettingEditor> _editors = new();
    private readonly ResolutionEditor _resolution = new(DisplayModes.OfPrimaryDisplay());
    private readonly Dictionary<string, Panel> _groupPanels = new();
    private readonly Dictionary<string, GoldButton> _groupButtons = new();

    public OptionsForm(string clientRoot)
    {
        _defaultsText = LauncherEnvironment.ReadText(Path.Combine(clientRoot, DefaultsFileName));
        var folder = UserFolderLocator.Resolve(clientRoot, Environment.GetEnvironmentVariable(UserFolderLocator.VariableName),
            Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), _defaultsText);
        _store = GameSettingsStore.Open(Path.Combine(folder, UserFolderLocator.ConfigFile),
            Path.Combine(clientRoot, UserFolderLocator.ConfigFile), _defaultsText);
        BuildWindow();
        ShowValues(_store);
        SelectGroup(GameSettingsCatalog.Groups[0]);
    }

    protected override void OnPaint(PaintEventArgs e) => LauncherTheme.PaintWindowBackground(e.Graphics, ClientRectangle);

    private void BuildWindow()
    {
        Text = "Opções do jogo";
        ClientSize = new Size(WindowWidth, WindowHeight);
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        ShowInTaskbar = false;
        StartPosition = FormStartPosition.CenterParent;
        BackColor = LauncherTheme.StoneDark;
        ForeColor = LauncherTheme.Text;
        Font = LauncherTheme.BodyFont(9.5f);
        DoubleBuffered = true;
        AutoScaleMode = AutoScaleMode.Dpi;
        AutoScaleDimensions = new SizeF(96f, 96f);

        var groupTop = EdgePadding;
        foreach (var group in GameSettingsCatalog.Groups)
        {
            AddGroup(group, groupTop);
            groupTop += 48;
        }

        BuildBottomBar();
    }

    private void AddGroup(string group, int top)
    {
        var button = new GoldButton { Text = group };
        button.SetBounds(EdgePadding, top, GroupColumnWidth - EdgePadding / 2, 40);
        button.Click += (_, _) => SelectGroup(group);
        Controls.Add(button);
        _groupButtons[group] = button;

        var panel = new Panel { BackColor = Color.FromArgb(160, LauncherTheme.Panel), AutoScroll = true, Visible = false };
        panel.SetBounds(GroupColumnWidth + EdgePadding, EdgePadding, WindowWidth - GroupColumnWidth - 2 * EdgePadding, WindowHeight - BottomBarHeight - 2 * EdgePadding + 8);
        panel.Controls.Add(BuildGroupTable(group));
        Controls.Add(panel);
        _groupPanels[group] = panel;
    }

    private TableLayoutPanel BuildGroupTable(string group)
    {
        var table = new TableLayoutPanel
        {
            ColumnCount = 2,
            AutoSize = true,
            Dock = DockStyle.Top,
            Padding = new Padding(12),
            BackColor = Color.Transparent,
        };
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 52));
        table.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 48));
        if (group == GameSettingsCatalog.GroupScreen)
        {
            AddRow(table, "Resolução", _resolution.Control);
        }

        foreach (var setting in GameSettingsCatalog.All.Where(setting => setting.Group == group))
        {
            var editor = CreateEditor(setting);
            _editors[setting] = editor;
            AddRow(table, setting.Label, editor.Control);
        }

        return table;
    }

    private static SettingEditor CreateEditor(GameSetting setting) => setting.Kind switch
    {
        SettingKind.Toggle => new ToggleEditor(),
        SettingKind.Range => new RangeEditor(setting.Min, setting.Max),
        _ => new ChoiceEditor(setting.Choices ?? []),
    };

    private static void AddRow(TableLayoutPanel table, string label, Control editor)
    {
        var text = new Label
        {
            Text = label,
            AutoSize = true,
            ForeColor = LauncherTheme.Text,
            BackColor = Color.Transparent,
            Anchor = AnchorStyles.Left,
            Margin = new Padding(3, 8, 3, 8),
        };
        table.Controls.Add(text);
        table.Controls.Add(editor);
    }

    private void BuildBottomBar()
    {
        var top = WindowHeight - BottomBarHeight + 12;
        var defaults = new GoldButton { Text = "Padrão" };
        defaults.SetBounds(GroupColumnWidth + EdgePadding, top, 110, 36);
        defaults.Click += (_, _) => ShowValues(GameSettingsStore.FromText(_defaultsText));

        var cancel = new GoldButton { Text = "Cancelar", DialogResult = DialogResult.Cancel };
        cancel.SetBounds(WindowWidth - EdgePadding - 110, top, 110, 36);

        var save = new GoldButton { Text = "Salvar", Primary = true };
        save.SetBounds(WindowWidth - EdgePadding - 230, top, 110, 36);
        save.Click += (_, _) => Save();

        Controls.AddRange([defaults, save, cancel]);
        AcceptButton = save;
        CancelButton = cancel;
        var tips = new ToolTip();
        tips.SetToolTip(save, "Grava em " + _store.ConfigPath);
        tips.SetToolTip(defaults, "Volta todas as opções desta janela ao padrão do jogo (grava ao Salvar)");
    }

    private void SelectGroup(string group)
    {
        foreach (var (name, panel) in _groupPanels)
        {
            panel.Visible = name == group;
            _groupButtons[name].Selected = name == group;
            _groupButtons[name].Invalidate();
        }
    }

    private void ShowValues(GameSettingsStore source)
    {
        foreach (var (setting, editor) in _editors)
        {
            editor.Value = source.Get(setting);
        }

        _resolution.Value = source.GetResolution();
    }

    private void Save()
    {
        foreach (var (setting, editor) in _editors)
        {
            _store.Set(setting, editor.Value);
        }

        var (width, height) = _resolution.Value;
        _store.SetResolution(width, height);
        try
        {
            _store.Save();
        }
        catch (Exception exception) when (exception is IOException or UnauthorizedAccessException)
        {
            MessageBox.Show(this, $"Não foi possível gravar as opções:\n{exception.Message}", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }

        DialogResult = DialogResult.OK;
        Close();
    }
}

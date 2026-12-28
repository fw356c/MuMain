namespace MuLauncher.Core;

/// <summary>
/// The game options the launcher offers: keys, valid values and defaults as the client reads them
/// (Data/GameConfig/GameConfigConstants.h, GameConfigValidation, the in-game options window). The resolution
/// ([Window] Width and Height) is edited as one choice of the display's modes, see <see cref="GameSettingsStore"/>.
/// Login, saved password and server keys are never part of it.
/// </summary>
public static class GameSettingsCatalog
{
    public const string GroupScreen = "Tela";
    public const string GroupSound = "Som";
    public const string GroupGraphics = "Gráficos";
    public const string GroupPerformance = "Desempenho";
    public const string GroupLanguage = "Idioma";

    public const string WindowSection = "Window";
    public const string WidthKey = "Width";
    public const string HeightKey = "Height";
    public const int DefaultWidth = 1024;
    public const int DefaultHeight = 768;

    private const string Render = "Render";
    private const string On = "1";
    private const string Off = "0";
    // AudioPlayer's MaxVolumeLevel.
    private const int MaxVolume = 10;
    // GameConfigValidation::ValidateRenderScale.
    private const int MinRenderScale = 50;
    private const int MaxRenderScale = 100;

    public static IReadOnlyList<string> Groups { get; } = [GroupScreen, GroupSound, GroupGraphics, GroupPerformance, GroupLanguage];

    public static IReadOnlyList<GameSetting> All { get; } =
    [
        new(GroupScreen, WindowSection, "Mode", "Modo", SettingKind.Choice, "Windowed",
            [new("Windowed", "Janela"), new("Borderless", "Tela cheia sem bordas"), new("Fullscreen", "Tela cheia")]),
        new(GroupScreen, Render, "VSync", "Sincronização vertical (VSync)", SettingKind.Toggle, On),
        new(GroupScreen, Render, "FpsCap", "Limite de FPS (sem VSync)", SettingKind.Choice, "-1",
            [new("24", "24"), new("30", "30"), new("60", "60"), new("120", "120"), new("144", "144"), new("-1", "Sem limite")]),
        new(GroupScreen, "UI", "UIScalePercent", "Escala da interface", SettingKind.Choice, "100",
            [new("75", "75%"), new("80", "80%"), new("90", "90%"), new("100", "100%"), new("125", "125%"), new("150", "150%")]),

        new(GroupSound, "Audio", "SoundVolume", "Volume dos efeitos", SettingKind.Range, "5", Min: 0, Max: MaxVolume),
        new(GroupSound, "Audio", "MusicVolume", "Volume da música", SettingKind.Range, "5", Min: 0, Max: MaxVolume),

        new(GroupGraphics, Render, "Look", "Visual", SettingKind.Choice, "Classic",
            [new("Classic", "Clássico"), new("Enhanced", "Melhorado")]),
        new(GroupGraphics, Render, "Antialiasing", "Antialiasing (visual melhorado)", SettingKind.Choice, "4",
            [new("0", "Desligado"), new("2", "2x"), new("4", "4x"), new("8", "8x")]),
        new(GroupGraphics, Render, "Anisotropy", "Filtro anisotrópico", SettingKind.Choice, "8",
            [new("1", "Desligado"), new("2", "2x"), new("4", "4x"), new("8", "8x"), new("16", "16x")]),
        new(GroupGraphics, Render, "RenderScale", "Escala de renderização (%)", SettingKind.Range, "100", Min: MinRenderScale, Max: MaxRenderScale),
        new(GroupGraphics, Render, "EnhancedLighting", "Iluminação melhorada", SettingKind.Toggle, On),
        new(GroupGraphics, Render, "DynamicLights", "Luzes dinâmicas", SettingKind.Toggle, On),
        new(GroupGraphics, Render, "PostProcessing", "Pós-processamento", SettingKind.Toggle, On),
        new(GroupGraphics, Render, "Bloom", "Bloom", SettingKind.Toggle, On),
        new(GroupGraphics, Render, "AmbientOcclusion", "Oclusão ambiente", SettingKind.Toggle, On),
        new(GroupGraphics, Render, "UseS6PlayerModels", "Modelos originais (S6) dos personagens", SettingKind.Toggle, On),

        new(GroupPerformance, Render, "DisableEffects", "Efeitos", SettingKind.Toggle, Off, Inverted: true),
        new(GroupPerformance, Render, "DisableParticles", "Partículas", SettingKind.Toggle, Off, Inverted: true),
        new(GroupPerformance, Render, "DisableSkillEffectModels", "Modelos dos efeitos de habilidades", SettingKind.Toggle, Off, Inverted: true),
        new(GroupPerformance, Render, "DisableBodyShadows", "Sombras dos corpos", SettingKind.Toggle, Off, Inverted: true),
        new(GroupPerformance, Render, "DisableWingShadow", "Sombra das asas", SettingKind.Toggle, Off, Inverted: true),
        new(GroupPerformance, Render, "DisableBoids", "Pássaros e peixes", SettingKind.Toggle, Off, Inverted: true),

        new(GroupLanguage, "UI", "Locale", "Idioma da interface", SettingKind.Choice, "en",
        [
            new("en", "English"), new("de", "Deutsch"), new("es", "Español"), new("id", "Bahasa Indonesia"),
            new("ja", "日本語"), new("pl", "Polski"), new("pt", "Português"), new("ru", "Русский"),
            new("tl", "Tagalog"), new("uk", "Українська"), new("zh-CN", "简体中文"), new("zh-TW", "繁體中文"),
        ]),
        new(GroupLanguage, "UI", "TranslateItemNames", "Traduzir nomes de itens e monstros", SettingKind.Toggle, Off),
        new(GroupLanguage, "LOGIN", "Language", "Textos dos dados do jogo", SettingKind.Choice, "Eng",
            [new("Eng", "English"), new("Por", "Português"), new("Spn", "Español")]),
    ];
}

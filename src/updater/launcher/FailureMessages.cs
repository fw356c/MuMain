using MuLauncher.Core;

namespace MuLauncher;

/// <summary>What the player reads when an update stops.</summary>
internal static class FailureMessages
{
    public static string For(UpdateFailure failure) => failure switch
    {
        UpdateFailure.NotConfigured => "Atualização não configurada nesta versão do launcher.",
        UpdateFailure.ServerUnavailable => "Servidor de atualização fora do ar ou sem internet. Tente de novo em instantes.",
        UpdateFailure.InvalidSignature => "Atualização inválida: a assinatura não confere. O jogo não será aberto.",
        UpdateFailure.InvalidManifest => "Atualização inválida: a lista de arquivos está com defeito. Avise a equipe.",
        UpdateFailure.HashMismatch => "Um arquivo chegou corrompido mesmo depois de 3 tentativas. Tente de novo.",
        UpdateFailure.FileInUse => "Não foi possível trocar um arquivo. Feche o jogo e tente de novo.",
        UpdateFailure.LauncherMismatch => "O launcher não conseguiu se atualizar. Baixe o cliente completo de novo.",
        _ => "A atualização falhou.",
    };
}

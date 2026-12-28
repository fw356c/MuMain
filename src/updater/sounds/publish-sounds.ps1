<#
.SYNOPSIS
Publica o pacote de sons e músicas no servidor de atualização (docs: src/updater/sounds/README.md).

.DESCRIPTION
Junta de Data\Sound e Data\Music só os arquivos que o jogo usa (used-files.txt), monta a lista com o tamanho e o
SHA-256 de cada um, assina a lista com a chave de atualização e envia tudo para a VM por scp. A chave privada não sai
deste computador: ela só é lida pelo openssl daqui.

.EXAMPLE
.\publish-sounds.ps1 -SshKey C:\caminho\da\chave-da-vm.key
#>
param(
    [Parameter(Mandatory = $true)][string]$SshKey,
    [string]$ClientFolder = 'C:\mu\MuMain Season2 Launcher',
    [string]$SigningKey = 'C:\mu\chaves-assinatura\mu-update-key.pem',
    [string]$Server = 'ubuntu@134.65.226.175',
    [string]$ServerFolder = '/opt/openmu-season2/server/updates',
    [string]$OpenSsl = 'C:\Program Files\Git\usr\bin\openssl.exe',
    [string]$WorkFolder = (Join-Path ([IO.Path]::GetTempPath()) 'mu-sounds'),
    # Só monta e assina o pacote em WorkFolder, sem enviar.
    [switch]$NoUpload
)

$ErrorActionPreference = 'Stop'
$utf8 = New-Object Text.UTF8Encoding $false

function Assert-File([string]$path, [string]$what) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "$what não encontrado: $path" }
}

function Invoke-Program([string]$program, [string[]]$arguments) {
    & $program @arguments
    if ($LASTEXITCODE -ne 0) { throw "$program falhou (código $LASTEXITCODE)." }
}

function ConvertTo-JsonText([string]$text) { '"' + $text.Replace('\', '\\').Replace('"', '\"') + '"' }

$list = Join-Path $PSScriptRoot 'used-files.txt'
Assert-File $list 'used-files.txt'
Assert-File $SigningKey 'A chave de atualização'
Assert-File $OpenSsl 'O openssl (vem com o Git para Windows)'
if (-not $NoUpload) { Assert-File $SshKey 'A chave SSH da VM' }

Write-Host '1/3 Lendo os sons...'
$entries = New-Object Collections.Generic.List[string]
$files = New-Object Collections.Generic.List[object]
$missing = New-Object Collections.Generic.List[string]
[long]$total = 0
$sha256 = [Security.Cryptography.SHA256]::Create()
foreach ($path in [IO.File]::ReadAllLines($list, $utf8)) {
    if (-not $path) { continue }
    $file = Join-Path $ClientFolder $path
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { $missing.Add($path); continue }
    $stream = [IO.File]::OpenRead($file)
    try {
        $size = $stream.Length
        $hash = [BitConverter]::ToString($sha256.ComputeHash($stream)).Replace('-', '').ToLowerInvariant()
    }
    finally { $stream.Dispose() }
    $entries.Add("{`"path`":$(ConvertTo-JsonText $path),`"size`":$size,`"sha256`":`"$hash`"}")
    $files.Add(@($path, $file))
    $total += $size
}
if ($files.Count -eq 0) { throw "Nenhum som encontrado em $ClientFolder\Data." }
Write-Host ("    {0} arquivos, {1:N0} MB. O jogo cita mais {2} que não estão nesta pasta (ficam sem som)." -f $files.Count, ($total / 1MB), $missing.Count)

Write-Host '2/3 Montando e assinando o pacote...'
[void](New-Item -ItemType Directory -Force -Path $WorkFolder)
$manifest = Join-Path $WorkFolder 'manifest.json'
$signature = Join-Path $WorkFolder 'manifest.sig'
$archive = Join-Path $WorkFolder 'sounds.zip'
$version = (Get-Date).ToUniversalTime().ToString('yyyyMMddHHmmss')
[IO.File]::WriteAllLines((Join-Path $WorkFolder 'missing.txt'), $missing, $utf8)
# "launch" is a field every PC manifest must have; nothing starts from this one.
[IO.File]::WriteAllText($manifest, "{`"version`":`"$version`",`"launch`":`"Main.exe`",`"files`":[`n" + ($entries -join ",`n") + "`n]}`n", $utf8)
Invoke-Program $OpenSsl @('dgst', '-sha256', '-sign', $SigningKey, '-out', $signature, $manifest)

Add-Type -AssemblyName System.IO.Compression
$output = [IO.File]::Create($archive)
try {
    # Explicit UTF-8: a few names are Korean.
    $zip = New-Object IO.Compression.ZipArchive($output, [IO.Compression.ZipArchiveMode]::Create, $true, $utf8)
    try {
        $signatureText = [Convert]::ToBase64String([IO.File]::ReadAllBytes($signature))
        $parts = @(
            @('manifest.json', [IO.File]::ReadAllBytes($manifest)),
            @('manifest.json.sig', $utf8.GetBytes($signatureText)))
        foreach ($part in $parts) {
            $target = $zip.CreateEntry($part[0]).Open()
            try { $target.Write($part[1], 0, $part[1].Length) } finally { $target.Dispose() }
        }
        foreach ($pair in $files) {
            $target = $zip.CreateEntry("files/$($pair[0])", [IO.Compression.CompressionLevel]::Fastest).Open()
            $source = [IO.File]::OpenRead($pair[1])
            try { $source.CopyTo($target) } finally { $source.Dispose(); $target.Dispose() }
        }
    }
    finally { $zip.Dispose() }
}
finally { $output.Dispose() }
Write-Host ("    {0} ({1:N0} MB)" -f $archive, ((Get-Item -LiteralPath $archive).Length / 1MB))

if ($NoUpload) { Write-Host 'Pronto (sem enviar).'; return }

Write-Host '3/3 Enviando para a VM...'
$remoteArchive = "$ServerFolder/.sounds.zip"
Invoke-Program 'scp' @('-i', $SshKey, $archive, "${Server}:$remoteArchive")
# Unpacked beside the old pack, which is replaced only when the new one is whole.
$unpack = "set -e; cd '$ServerFolder'; rm -rf .sounds-new .sounds-old; python3 -m zipfile -e .sounds.zip .sounds-new; " +
    "chmod -R a+rX .sounds-new; if [ -d sounds ]; then mv sounds .sounds-old; fi; mv .sounds-new sounds; " +
    'rm -rf .sounds-old .sounds.zip; echo Publicado: $(find sounds/files -type f | wc -l) arquivos'
Invoke-Program 'ssh' @('-i', $SshKey, $Server, $unpack)
Remove-Item -LiteralPath $archive
Write-Host 'Pronto.'

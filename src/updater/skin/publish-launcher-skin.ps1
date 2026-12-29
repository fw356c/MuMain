<#
.SYNOPSIS
Publica as imagens do launcher no servidor de atualização (docs: src/updater/skin/README.md).

.DESCRIPTION
Pega as imagens da pasta launcher-skin deste computador, monta a lista com o tamanho e o SHA-256 de cada uma, assina a
lista com a chave de atualização e envia tudo para a VM por scp. A chave privada não sai deste computador: ela só é
lida pelo openssl daqui.

.EXAMPLE
.\publish-launcher-skin.ps1 -SshKey C:\caminho\da\chave-da-vm
#>
param(
    [Parameter(Mandatory = $true)][string]$SshKey,
    [string]$SkinFolder = 'C:\mu\MuMain Season2 Launcher\launcher-skin',
    [string]$SigningKey = 'C:\mu\chaves-assinatura\mu-update-key.pem',
    [string]$Server = 'ubuntu@134.65.226.175',
    [string]$ServerFolder = '/opt/openmu-season2/server/updates',
    [string]$OpenSsl = 'C:\Program Files\Git\usr\bin\openssl.exe',
    [string]$WorkFolder = (Join-Path ([IO.Path]::GetTempPath()) 'mu-launcher-skin'),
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

function Add-Entry([IO.Compression.ZipArchive]$zip, [string]$name, [byte[]]$content) {
    $target = $zip.CreateEntry($name).Open()
    try { $target.Write($content, 0, $content.Length) } finally { $target.Dispose() }
}

Assert-File (Join-Path $SkinFolder 'header.jpg') 'A imagem do topo (header.jpg)'
Assert-File $SigningKey 'A chave de atualização'
Assert-File $OpenSsl 'O openssl (vem com o Git para Windows)'
if (-not $NoUpload) { Assert-File $SshKey 'A chave SSH da VM' }

Write-Host '1/2 Montando e assinando o pacote...'
$pictures = @(Get-ChildItem -LiteralPath $SkinFolder -File | Where-Object { '.jpg', '.png', '.ico' -contains $_.Extension } | Sort-Object Name)
$odd = @($pictures | Where-Object { $_.Name -notmatch '^[A-Za-z0-9._-]+$' })
if ($odd.Count -gt 0) { throw "Use só letras sem acento, números, ponto, hífen e _ no nome: $($odd.Name -join ', ')" }

$entries = foreach ($picture in $pictures) {
    $hash = (Get-FileHash -LiteralPath $picture.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    "{`"path`":`"launcher-skin/$($picture.Name)`",`"size`":$($picture.Length),`"sha256`":`"$hash`"}"
}

[void](New-Item -ItemType Directory -Force -Path $WorkFolder)
$manifest = Join-Path $WorkFolder 'manifest.json'
$signature = Join-Path $WorkFolder 'manifest.sig'
$archive = Join-Path $WorkFolder 'launcher-skin.zip'
$version = (Get-Date).ToUniversalTime().ToString('yyyyMMddHHmmss')
# "launch" is a field every PC manifest must have; nothing starts from this one.
[IO.File]::WriteAllText($manifest, "{`"version`":`"$version`",`"launch`":`"Main.exe`",`"files`":[`n" + ($entries -join ",`n") + "`n]}`n", $utf8)
Invoke-Program $OpenSsl @('dgst', '-sha256', '-sign', $SigningKey, '-out', $signature, $manifest)

Add-Type -AssemblyName System.IO.Compression
$output = [IO.File]::Create($archive)
try {
    $zip = New-Object IO.Compression.ZipArchive($output, [IO.Compression.ZipArchiveMode]::Create, $true, $utf8)
    try {
        Add-Entry $zip 'manifest.json' ([IO.File]::ReadAllBytes($manifest))
        Add-Entry $zip 'manifest.json.sig' ($utf8.GetBytes([Convert]::ToBase64String([IO.File]::ReadAllBytes($signature))))
        foreach ($picture in $pictures) {
            Add-Entry $zip "files/launcher-skin/$($picture.Name)" ([IO.File]::ReadAllBytes($picture.FullName))
        }
    }
    finally { $zip.Dispose() }
}
finally { $output.Dispose() }
Write-Host ("    {0} imagem(ns): {1}" -f $pictures.Count, ($pictures.Name -join ', '))

if ($NoUpload) { Write-Host "Pronto (sem enviar): $archive"; return }

Write-Host '2/2 Enviando para a VM...'
Invoke-Program 'scp' @('-i', $SshKey, $archive, "${Server}:$ServerFolder/.launcher-skin.zip")
# Unpacked beside the old pack, which is replaced only when the new one is whole. The Android app's pictures, which
# its build fetches from the same folder, stay.
$unpack = "set -e; cd '$ServerFolder'; rm -rf .launcher-skin-new .launcher-skin-old; python3 -m zipfile -e .launcher-skin.zip .launcher-skin-new; " +
    'if [ -f launcher-skin/android-marca.zip ]; then cp -p launcher-skin/android-marca.zip .launcher-skin-new/; fi; ' +
    'chmod -R a+rX .launcher-skin-new; if [ -d launcher-skin ]; then mv launcher-skin .launcher-skin-old; fi; mv .launcher-skin-new launcher-skin; ' +
    'rm -rf .launcher-skin-old .launcher-skin.zip; echo Publicado: $(find launcher-skin/files -type f | wc -l) imagens'
Invoke-Program 'ssh' @('-i', $SshKey, $Server, $unpack)
Remove-Item -LiteralPath $archive
Write-Host 'Pronto.'

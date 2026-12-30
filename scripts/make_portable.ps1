# ポータブル版の zip を作る: dist\karikari-<版>-portable.zip
#   powershell -ExecutionPolicy Bypass -File scripts\make_portable.ps1
# 中身は karikari\ フォルダにまとめる（展開時に散らばらず、exe と DLL が離れないように）
param(
    [string]$Root = (Split-Path -Parent $PSScriptRoot),
    [string]$OutDir = '',
    [switch]$Force   # 既存の zip を置き換える
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
if (-not $OutDir) { $OutDir = Join-Path $Root 'dist' }

function Get-Version([string]$file, [string]$pattern) {
    $m = [regex]::Match([IO.File]::ReadAllText((Join-Path $Root $file)), $pattern)
    if (-not $m.Success) { throw "$file からバージョンを読み取れません" }
    $m.Groups[1].Value
}
function Get-StreamHash([IO.Stream]$s) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try { [BitConverter]::ToString($sha.ComputeHash($s)) } finally { $sha.Dispose() }
}
function Get-FileSha([string]$path) {
    $s = [IO.File]::OpenRead($path)
    try { Get-StreamHash $s } finally { $s.Dispose() }
}

$version = Get-Version 'src\app.h' '#define KARIKARI_VERSION L"([0-9.]+)"'
$issVersion = Get-Version 'installer\karikari.iss' '#define MyAppVersion "([0-9.]+)"'
if ($version -ne $issVersion) { throw "バージョンが一致しません: app.h=$version karikari.iss=$issVersion" }

$sources = [ordered]@{
    'karikari.exe' = 'build\Release\karikari.exe'
    '7z.dll'       = 'third_party\7z.dll'
    'libmpv-2.dll' = 'third_party\libmpv-2.dll'
    'karikari_ai.dll' = 'third_party\karikari_ai.dll'
    'LICENSE-AI.txt' = 'ai\LICENSE.txt' # karikari_ai.dll の中のライブラリの分
    'LICENSE.txt'  = 'LICENSE'
    'readme.txt'   = 'installer\readme.txt' # 利用者向けの説明書（Vector は同梱が条件）
}
foreach ($src in $sources.Values) {
    $item = Get-Item -LiteralPath (Join-Path $Root $src) -ErrorAction SilentlyContinue
    if (-not $item -or $item.Length -eq 0) { throw "ファイルがありません: $src" }
}
# 古いビルドを配らない
$exe = Join-Path $Root $sources['karikari.exe']
$exeText = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($exe))
$exeOdd = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($exe), 1, [int]((Get-Item -LiteralPath $exe).Length - 1))
if (-not ($exeText.Contains("$version") -or $exeOdd.Contains("$version"))) { throw "exe のバージョンが $version ではありません。ビルドし直してください" }
foreach ($src in (Get-ChildItem -LiteralPath (Join-Path $Root 'src') -File)) {
    if ($src.LastWriteTimeUtc -gt (Get-Item -LiteralPath $exe).LastWriteTimeUtc) { throw "ビルド後にソースが変更されています: $($src.Name)" }
}

$zip = Join-Path $OutDir "karikari-$version-portable.zip"
if ((Test-Path -LiteralPath $zip) -and -not $Force) { throw "既にあります（置き換えるには -Force）: $zip" }
New-Item -ItemType Directory -Force $OutDir | Out-Null

# 途中で失敗しても、不完全な zip や既存の zip の消失が起きないよう、別名で作ってから置き換える
$tmp = "$zip.$PID.tmp"
try {
    $archive = [IO.Compression.ZipFile]::Open($tmp, 'Create')
    try {
        foreach ($name in $sources.Keys) {
            # 区切りは必ず / にする（標準の Compress-Archive は \ を書き込み、他の展開ソフトで問題になる）
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $Root $sources[$name]), "karikari/$name", 'Optimal')
        }
    } finally { $archive.Dispose() }

    # 読み直して照合
    $archive = [IO.Compression.ZipFile]::OpenRead($tmp)
    try {
        if ($archive.Entries.Count -ne $sources.Count) { throw 'zip のファイル数が違います' }
        foreach ($name in $sources.Keys) {
            $entry = $archive.GetEntry("karikari/$name")
            if (-not $entry) { throw "zip に $name がありません" }
            $s = $entry.Open()
            try { $hash = Get-StreamHash $s } finally { $s.Dispose() }
            if ($hash -ne (Get-FileSha (Join-Path $Root $sources[$name]))) { throw "zip の $name の内容が違います" }
        }
    } finally { $archive.Dispose() }
    Move-Item -LiteralPath $tmp -Destination $zip -Force
} finally {
    if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Force }
}
Write-Output "OK: $zip ($([math]::Round((Get-Item -LiteralPath $zip).Length / 1MB, 1)) MB)"

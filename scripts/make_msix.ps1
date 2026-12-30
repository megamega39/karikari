# Microsoft Store に出す MSIX を作る: dist\karikari-<版>.msix
#   powershell -ExecutionPolicy Bypass -File scripts\make_msix.ps1
# 署名はしない（ストアが署名する）。手元で試すときは、出来た msix_layout を
#   Add-AppxPackage -Register dist\msix_layout\AppxManifest.xml
# で入れる（Windows の開発者モードが必要）
param(
    [string]$Root = (Split-Path -Parent $PSScriptRoot)
)
$ErrorActionPreference = 'Stop'

$m = [regex]::Match([IO.File]::ReadAllText((Join-Path $Root 'src\app.h')), '#define KARIKARI_VERSION L"([0-9]+)\.([0-9]+)\.([0-9]+)"')
if (-not $m.Success) { throw 'src\app.h から版を読み取れません' }
$version = '{0}.{1}.{2}' -f $m.Groups[1].Value, $m.Groups[2].Value, $m.Groups[3].Value
$pkgVersion = "$version.0" # ストアは4つ目を 0 にする決まり

$makeappx = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin\*\x64\makeappx.exe' -ErrorAction SilentlyContinue |
    Sort-Object FullName | Select-Object -Last 1
if (-not $makeappx) { throw 'makeappx.exe が見つかりません（Windows SDK が必要）' }

$dist = Join-Path $Root 'dist'
$layout = Join-Path $dist 'msix_layout'
if (Test-Path $layout) { Remove-Item -Recurse -Force $layout }
New-Item -ItemType Directory -Force (Join-Path $layout 'Assets') | Out-Null

$files = [ordered]@{
    'karikari.exe' = 'build\Release\karikari.exe'
    '7z.dll'       = 'third_party\7z.dll'
    'libmpv-2.dll' = 'third_party\libmpv-2.dll'
    'karikari_ai.dll' = 'third_party\karikari_ai.dll'
    'LICENSE-AI.txt' = 'ai\LICENSE.txt' # karikari_ai.dll の中のライブラリの分
    'LICENSE.txt'  = 'LICENSE'
}
foreach ($name in $files.Keys) {
    $src = Join-Path $Root $files[$name]
    if (-not (Test-Path $src) -or (Get-Item $src).Length -eq 0) { throw "ファイルがありません: $($files[$name])" }
    Copy-Item $src (Join-Path $layout $name)
}
Copy-Item (Join-Path $Root 'installer\msix\Assets\*.png') (Join-Path $layout 'Assets')

$manifest = [IO.File]::ReadAllText((Join-Path $Root 'installer\msix\AppxManifest.xml'))
$manifest = $manifest.Replace('@VERSION@', $pkgVersion)
[IO.File]::WriteAllText((Join-Path $layout 'AppxManifest.xml'), $manifest, (New-Object Text.UTF8Encoding($false)))

$out = Join-Path $dist "karikari-$version.msix"
& $makeappx.FullName pack /d $layout /p $out /o /h SHA256 | Out-Null
if ($LASTEXITCODE -ne 0) { throw "makeappx が失敗しました ($LASTEXITCODE)" }
'OK: {0} ({1:N1} MB, {2})' -f $out, ((Get-Item $out).Length / 1MB), $pkgVersion

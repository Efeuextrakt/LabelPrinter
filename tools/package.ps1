# Packages a release: release\LabelPrinter-<version>-win64\ + .zip + release notes, from an already built exe.
# Called by `build.bat package` (clean build + self-test first). Fails if the exe version differs from
# src\version.h or CHANGELOG.md has no section for the version, so a release never ships with stale metadata.
param(
    [Parameter(Mandatory = $true)][string]$Exe
)
$ErrorActionPreference = 'Stop'
trap { Write-Host "FEHLER: $_"; exit 1 }
$root = Split-Path -Parent $PSScriptRoot

$versionH = Get-Content (Join-Path $root 'src\version.h') -Raw
if ($versionH -notmatch 'LABELPRINTER_VERSION_STR "(\d+\.\d+\.\d+)"') { throw 'LABELPRINTER_VERSION_STR not found in src\version.h' }
$version = $Matches[1]

$fileVersion = (Get-Item $Exe).VersionInfo.ProductVersion
if (-not $fileVersion -or -not $fileVersion.StartsWith("$version.")) {
    throw "LabelPrinter.exe ProductVersion '$fileVersion' != $version (src\app.rc)"
}

$changelog = Get-Content (Join-Path $root 'CHANGELOG.md') -Raw -Encoding utf8
$section = [regex]::Match($changelog, "(?ms)^## $([regex]::Escape($version)) - [^\r\n]+\r?\n(.*?)(?=^## |\z)")
if (-not $section.Success) { throw "CHANGELOG.md has no '## $version - <date>' section" }

$name = "LabelPrinter-$version-win64"
$out = Join-Path $root 'release'
$stage = Join-Path $out $name
$zip = Join-Path $out "$name.zip"
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
if (Test-Path $zip) { Remove-Item $zip -Force }
New-Item -ItemType Directory $stage | Out-Null

Copy-Item $Exe (Join-Path $stage 'LabelPrinter.exe')
foreach ($f in 'README.md', 'LICENSE.md', 'THIRD_PARTY_LICENSES.txt', 'CHANGELOG.md', 'logo.png') {
    Copy-Item (Join-Path $root $f) $stage
}
# The README links into docs/ (manual, screenshot) - ship them so the links work offline.
$docs = Join-Path $stage 'docs'
New-Item -ItemType Directory $docs, (Join-Path $docs 'screenshots') | Out-Null
Copy-Item (Join-Path $root 'docs\*.md') $docs
Copy-Item (Join-Path $root 'docs\screenshots\*') (Join-Path $docs 'screenshots')

Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -CompressionLevel Optimal
$sha = [System.Security.Cryptography.SHA256]::Create()
$stream = [System.IO.File]::OpenRead($zip)
try { $hash = -join ($sha.ComputeHash($stream) | ForEach-Object { $_.ToString('x2') }) } finally { $stream.Dispose(); $sha.Dispose() }

# Body for the GitHub release page.
$notes = @"
## LabelPrinter $version

$($section.Groups[1].Value.Trim())

### Download

``$name.zip`` - entpacken und ``LabelPrinter.exe`` starten (64-Bit Windows 10/11, keine Installation, keine Laufzeitbibliotheken).

SHA-256: ``$hash``

LabelPrinter steht unter der MIT-Lizenz (siehe ``LICENSE.md`` im Zip).
"@
[IO.File]::WriteAllText((Join-Path $out "RELEASE_NOTES-$version.md"), $notes, (New-Object Text.UTF8Encoding $false))

Write-Host ""
Write-Host "Paket $name erstellt"
Write-Host "  $zip  ($([math]::Round((Get-Item $zip).Length / 1MB, 2)) MB)"
Write-Host "  SHA-256 $hash"
Write-Host "  Release-Notes: release\RELEASE_NOTES-$version.md"

param(
    [string]$BuildDir = (Join-Path $PSScriptRoot '../../build-rel'),
    [string]$OutDir = (Join-Path $PSScriptRoot '../../dist'),
    [string]$Name = ('ZoidsPC-' + (Get-Date -Format 'yyyyMMdd'))
)

$ErrorActionPreference = 'Stop'
$repo = Join-Path $PSScriptRoot '../..'
$docs = @(
    'port/package/LEEME.txt',
    'port/package/LEEME-LAN.txt',
    'port/package/JUGAR-ANFITRION.bat',
    'port/package/JUGAR-UNIRSE.bat',
    'port/package/JUGAR-COOP-ANFITRION.bat',
    'port/package/JUGAR-COOP-UNIRSE.bat',
    'CREDITS.md',
    'LICENSE',
    'NOTICE',
    'port/deps/vcdiff/LICENSE-vcdiff.txt'
)
$files = @('zoids_launcher.exe', 'zoids_update.exe', 'zoids_bl.exe', 'SDL3.dll', 'zoids_extract.exe')
$folders = @('shaders', 'ui')

if ([string]::IsNullOrWhiteSpace($Name) -or $Name -in @('.', '..') -or
    $Name.IndexOfAny([System.IO.Path]::GetInvalidFileNameChars()) -ge 0 -or
    $Name -match '[\\/]') {
    throw 'Name must be a single valid folder name.'
}
foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath (Join-Path $BuildDir $file) -PathType Leaf)) {
        throw "Required file is missing: $(Join-Path $BuildDir $file)"
    }
}
foreach ($folder in $folders) {
    if (-not (Test-Path -LiteralPath (Join-Path $BuildDir $folder) -PathType Container)) {
        throw "Required folder is missing: $(Join-Path $BuildDir $folder)"
    }
}
foreach ($file in $docs) {
    if (-not (Test-Path -LiteralPath (Join-Path $repo $file) -PathType Leaf)) {
        throw "Required document is missing: $(Join-Path $repo $file)"
    }
}

# Check every copied tree, including the roots, before copying anything.
$sources = @($files | ForEach-Object { Get-Item -LiteralPath (Join-Path $BuildDir $_) -Force })
$sources += @($folders | ForEach-Object { Get-Item -LiteralPath (Join-Path $BuildDir $_) -Force })
$sources += @($docs | ForEach-Object { Get-Item -LiteralPath (Join-Path $repo $_) -Force })
foreach ($source in $sources) {
    $items = @($source)
    if ($source.PSIsContainer) {
        $items += @(Get-ChildItem -LiteralPath $source.FullName -Force -Recurse)
    }
    foreach ($item in $items) {
        if (($item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) -ne 0) {
            throw "Refusing to copy a link or reparse point: $($item.FullName)"
        }
        if ($item.Name -match '^(data-pc|data-vs3|save|save-vs3|CMakeFiles)$' -or
            $item.Name -match '^(voicecheck.*|zoids_textest\.exe|zoids_dtk2wav\.exe|CMakeCache\.txt|build\.ninja|cmake_install\.cmake)$') {
            throw "Refusing to copy excluded content: $($item.FullName)"
        }
    }
}

$destination = Join-Path $OutDir $Name
$zip = Join-Path $OutDir ($Name + '.zip')
if ((Test-Path -LiteralPath $destination) -or (Test-Path -LiteralPath $zip)) {
    throw "Destination folder or zip already exists: $destination / $zip"
}
New-Item -ItemType Directory -Path $destination -Force | Out-Null
foreach ($file in $files) {
    Copy-Item -LiteralPath (Join-Path $BuildDir $file) -Destination $destination
}
foreach ($folder in $folders) {
    Copy-Item -LiteralPath (Join-Path $BuildDir $folder) -Destination $destination -Recurse
}
foreach ($file in $docs) {
    Copy-Item -LiteralPath (Join-Path $repo $file) -Destination $destination
}
Compress-Archive -LiteralPath $destination -DestinationPath $zip -CompressionLevel Optimal
$archive = Get-Item -LiteralPath $zip
Write-Host ("Package: {0} ({1:N2} MB)" -f $archive.FullName, ($archive.Length / 1MB))

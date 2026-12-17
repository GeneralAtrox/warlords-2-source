# Double-click for Classic first. Use -Edition Deluxe for the console player,
# -GameFolder PATH to change the saved install, or -BuildOnly to build without data.
[CmdletBinding(PositionalBinding = $false)]
param(
    [switch]$BuildOnly,
    [switch]$ChooseAssets,
    [switch]$Headless,
    [string]$GameFolder,
    [ValidateSet('Auto', 'Classic', 'Deluxe')]
    [string]$Edition = 'Auto',
    [Parameter(ValueFromRemainingArguments = $true)]
    [string[]]$GameArgs
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build\native'
$exeDir = Join-Path $build 'src\modern\warlords2-classic\Release'
$iniPath = Join-Path $root 'warlords2.ini'
$BuildOnly = $BuildOnly -or $env:W2_BUILD_ONLY
if ($Headless) { $Edition = 'Classic' }

function Invoke-BuildStep($tool, $arguments, $seconds) {
    $info = New-Object System.Diagnostics.ProcessStartInfo $tool, $arguments
    $info.UseShellExecute = $false
    $process = [Diagnostics.Process]::Start($info)
    if (-not $process.WaitForExit($seconds * 1000)) {
        & taskkill.exe /PID $process.Id /T /F
        throw "$tool timed out after $seconds seconds."
    }
    if ($process.ExitCode -ne 0) { throw "$tool failed with exit code $($process.ExitCode)." }
}

function Refresh-ProcessPath {
    $machine = [Environment]::GetEnvironmentVariable('Path', 'Machine')
    $user = [Environment]::GetEnvironmentVariable('Path', 'User')
    $env:Path = (@($machine, $user) | Where-Object { $_ }) -join ';'
}

function Install-WingetPackage($id, $label, $extraArgs = @()) {
    $winget = Get-Command winget.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $winget) {
        throw "$label is missing and winget is not available. Install $label manually and re-run play game.bat."
    }
    Write-Host "Installing missing dependency: $label ($id)..." -ForegroundColor Cyan
    & $winget.Source install --id $id -e --accept-package-agreements --accept-source-agreements @extraArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Failed to install $label via winget (exit code $LASTEXITCODE)."
    }
    Refresh-ProcessPath
}

function Initialize-Build {
    $where = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs = $null
    if (Test-Path -LiteralPath $where) {
        $vs = & $where -latest -products '*' -version '[17.0,)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json |
            ConvertFrom-Json | Select-Object -First 1
    }
    if (-not $vs) {
        Install-WingetPackage 'Microsoft.VisualStudio.2022.BuildTools' 'Visual Studio 2022 C++ Build Tools' @(
            '--override', '--wait --passive --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.CMake.Project --includeRecommended'
        )
        if (Test-Path -LiteralPath $where) {
            $vs = & $where -latest -products '*' -version '[17.0,)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -format json |
                ConvertFrom-Json | Select-Object -First 1
        }
        if (-not $vs) { throw 'Visual Studio C++ x64 Build Tools are missing.' }
    }
    $major = $vs.installationVersion.Split('.')[0]
    $generator = "Visual Studio $major $($vs.catalog.productLineVersion)"
    $bundled = Join-Path $vs.installationPath 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    $onPath = Get-Command cmake.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    foreach ($candidate in @($onPath.Source, $bundled)) {
        if ($candidate -and (Test-Path -LiteralPath $candidate) -and
            ((& $candidate --help) -match [regex]::Escape($generator))) {
            Invoke-BuildStep $candidate "-S `"$root`" -B `"$build`" -G `"$generator`" -A x64 -DCMAKE_GENERATOR_INSTANCE=`"$($vs.installationPath)`"" 120
            return $candidate
        }
    }
    Install-WingetPackage 'Kitware.CMake' 'CMake'
    $onPath = Get-Command cmake.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    $defaultCmake = Join-Path $env:ProgramFiles 'CMake\bin\cmake.exe'
    foreach ($candidate in @($onPath.Source, $defaultCmake, $bundled)) {
        if ($candidate -and (Test-Path -LiteralPath $candidate) -and
            ((& $candidate --help) -match [regex]::Escape($generator))) {
            Invoke-BuildStep $candidate "-S `"$root`" -B `"$build`" -G `"$generator`" -A x64 -DCMAKE_GENERATOR_INSTANCE=`"$($vs.installationPath)`"" 120
            return $candidate
        }
    }
    throw "Install CMake with support for $generator, or the Visual Studio CMake tools."
}

function Build-Game($target, $exe) {
    Invoke-BuildStep $cmake "--build `"$build`" --config Release --target $target --parallel 4" 600
    if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing build output $exe" }
    Write-Host "Built $exe"
}

function Get-Installation($folder) {
    if (-not $folder -or -not (Test-Path -LiteralPath $folder -PathType Container)) { return }
    $path = (Get-Item -LiteralPath $folder).FullName.TrimEnd('\')
    $prefix = (Join-Path $root 'build') + '\'
    if (($path + '\').StartsWith($prefix, 'OrdinalIgnoreCase') -or
        $prefix.StartsWith(($path + '\'), 'OrdinalIgnoreCase')) { return }

    if ($Edition -ne 'Deluxe' -and (Test-Path -LiteralPath "$path\WARLORD2.EXE" -PathType Leaf) -and
        (Test-Path -LiteralPath "$path\START\SSG.PCK" -PathType Leaf) -and
        (Test-Path -LiteralPath "$path\DATA\SCENARIO.DAT" -PathType Leaf) -and
        (Test-Path -LiteralPath "$path\PICS" -PathType Container)) {
        return @{ Edition = 'Classic'; Folder = $path }
    }
    if ($Edition -ne 'Classic' -and (Test-Path -LiteralPath "$path\W2.EXE" -PathType Leaf) -and
        (Test-Path -LiteralPath "$path\SCENARIO" -PathType Container) -and
        (Test-Path -LiteralPath "$path\ARMY" -PathType Container)) {
        foreach ($catalog in 'SCENARIO.ALL', 'SCENARIO.DAT', 'DEMOSCEN.DAT') {
            if (Test-Path -LiteralPath "$path\DATA\$catalog" -PathType Leaf) {
                return @{ Edition = 'Deluxe'; Folder = $path }
            }
        }
    }
}

function Get-Libraries {
    $steam = Get-ItemPropertyValue 'HKCU:\Software\Valve\Steam' SteamPath -ErrorAction SilentlyContinue
    foreach ($base in @($steam, "${env:ProgramFiles(x86)}\Steam", "$env:ProgramFiles\Steam")) {
        if (-not $base) { continue }
        "$base\steamapps\common"
        $vdf = "$base\steamapps\libraryfolders.vdf"
        foreach ($line in Get-Content -LiteralPath $vdf -Encoding UTF8 -ErrorAction SilentlyContinue) {
            if ($line -match '^\s*"(?:path|\d+)"\s+"([A-Za-z]:[\\/][^"]+)"') {
                $library = $Matches[1].Replace('\\', '\')
                "$library\steamapps\common"
            }
        }
    }
    "${env:ProgramFiles(x86)}\GOG Galaxy\Games"
    "$env:ProgramFiles\GOG Galaxy\Games"
    foreach ($drive in [IO.DriveInfo]::GetDrives()) {
        if ($drive.DriveType -ne 'Fixed') { continue }
        "$($drive.Name)GOG Games"
        "$($drive.Name)Games\GOG Games"
        "$($drive.Name)Games\GOG Galaxy\Games"
        "$($drive.Name)GOG Galaxy\Games"
    }
}

function Find-Installation {
    $folders = @($env:W2_CLASSIC_INSTALL, $env:W2_DELUXE_INSTALL)
    foreach ($library in (Get-Libraries | Select-Object -Unique)) {
        foreach ($game in Get-ChildItem -LiteralPath $library -Filter '*Warlords*' -Directory -ErrorAction SilentlyContinue) {
            $folders += $game.FullName
            $folders += (Get-ChildItem -LiteralPath $game.FullName -Directory -ErrorAction SilentlyContinue).FullName
        }
    }
    # A developer's separate DOS install may be recorded in the ignored locations table.
    foreach ($line in Get-Content -LiteralPath "$root\LOCATIONS.md" -Encoding UTF8 -ErrorAction SilentlyContinue) {
        if ($line -match '^\|\s*\**(?:Classic|Deluxe) [\d.a]+ install.*\|\s*`([^`]+)`\s*\|') {
            $folders += $Matches[1]
        }
    }
    $deluxe = $null
    foreach ($folder in $folders) {
        $found = Get-Installation $folder
        if ($found.Edition -eq 'Classic') { return $found }
        if ($found -and -not $deluxe) { $deluxe = $found }
    }
    return $deluxe
}

function Resolve-Installation {
    if ($GameFolder) {
        $found = Get-Installation $GameFolder
        if (-not $found) { throw "Invalid Warlords II $Edition installation outside build\: $GameFolder" }
        return $found
    }
    if (-not $ChooseAssets) {
        foreach ($line in Get-Content -LiteralPath $iniPath -Encoding UTF8 -ErrorAction SilentlyContinue) {
            if ($line -match '^GameFolder=(.+)$') {
                $found = Get-Installation $Matches[1]
                if ($found) { return $found }
            }
        }
        $found = Find-Installation
        if ($found) { return $found }
    }
    if ($Headless) { throw 'No Classic installation found. Supply -GameFolder.' }
    while ($true) {
        $path = Read-Host 'Enter the Warlords II installation folder, or press Enter to browse'
        if ([string]::IsNullOrWhiteSpace($path)) {
            Add-Type -AssemblyName System.Windows.Forms
            $picker = New-Object System.Windows.Forms.FolderBrowserDialog
            try {
                $picker.Description = 'Select the Classic (WARLORD2.EXE) or Deluxe (W2.EXE) installation'
                $picker.ShowNewFolderButton = $false
                if ($picker.ShowDialog() -ne 'OK') { return }
                $path = $picker.SelectedPath
            } finally { $picker.Dispose() }
        }
        $found = Get-Installation $path.Trim().Trim('"', "'")
        if ($found) { return $found }
        Write-Warning "Choose a complete $Edition installation outside the build directory."
    }
}

function Get-ClassicCopy($source) {
    # WAR2 opens DATA/OPTIONS.DAT relative to INSTALL for writing. Keep a private
    # copy per install, including local options across launches. Never link it.
    $hash = [Security.Cryptography.SHA256]::Create()
    try { $key = [BitConverter]::ToString($hash.ComputeHash([Text.Encoding]::UTF8.GetBytes($source))).Substring(0, 23) }
    finally { $hash.Dispose() }
    $dest = Join-Path $root "Classic-$key"
    if (-not (Test-Path -LiteralPath "$dest\.ready")) {
        $null = New-Item -ItemType Directory -Force -Path $dest
        foreach ($item in Get-ChildItem -LiteralPath $source) {
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
            if ($item.PSIsContainer -or $item.Extension -in '.PAL','.PCK','.FIN','.FNT') {
                Copy-Item -LiteralPath $item.FullName -Destination $dest -Recurse -Force
            }
        }
        $options = Get-Item -LiteralPath "$dest\DATA\OPTIONS.DAT"
        $options.IsReadOnly = $false
        $null = New-Item -ItemType File -Path "$dest\.ready"
    }
    return $dest
}

try {
    $cmake = Initialize-Build
    $classic = Join-Path $exeDir 'WAR2.exe'
    Build-Game 'warlords2_classic_game' $classic
    if ($BuildOnly) { exit 0 }
    $game = Resolve-Installation
    if (-not $game) { exit 0 }

    Write-Host "Using $($game.Edition) at $($game.Folder)"
    if ($game.Edition -eq 'Deluxe') {
        $builtExe = Join-Path $build 'src\modern\warlords2-deluxe\Release\w2dplay.exe'
        Build-Game 'w2dplay' $builtExe
        $exe = Join-Path $root 'w2dplay.exe'
        Copy-Item -LiteralPath $builtExe -Destination $exe -Force
        $launchArgs = @('--new', $game.Folder)
    } else {
        $exe = Join-Path $root 'WAR2.exe'
        Copy-Item -LiteralPath $classic -Destination $exe -Force
        $launchArgs = @(Get-ClassicCopy $game.Folder)
        if ($Headless) { $launchArgs += '--headless' }
    }
    "[Warlords II]`r`nGameFolder=$($game.Folder)" | Set-Content -LiteralPath $iniPath -Encoding UTF8
    Push-Location -LiteralPath $root
    try {
        & $exe @launchArgs @GameArgs
        exit $LASTEXITCODE
    } finally { Pop-Location }
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    if (-not $BuildOnly -and -not $Headless -and -not $env:W2_NO_PAUSE) { Read-Host 'Press Enter to close' }
    exit 1
}

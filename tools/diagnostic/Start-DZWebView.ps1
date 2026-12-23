# Explicit, local DayZDiag launch. Uses the exact PBOs from dist by default.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$DayZPath,
    [Parameter(Mandatory)][ValidatePattern('^v[0-9]{2,4}$')][string]$Run,
    [ValidateSet(1920)][int]$Width = 1920,
    [ValidateSet(1080)][int]$Height = 1080,
    [ValidateSet('Local','Remote','Image')][string]$Scenario = 'Local',
    [ValidateRange(1,65535)][int]$RemotePort = 18647,
    [ValidatePattern('^v[0-9]{2,4}$')][string]$ProfileRun,
    [switch]$Manual,
    [switch]$TraceUI,
    [switch]$PackCore,
    [string]$PboConsole
)

$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$root = Join-Path $project 'workspace\diagnostic'
$base = Join-Path $root $Run
$cwd = Join-Path $root 'run'
$game = Get-Item -LiteralPath (Join-Path $DayZPath 'DayZDiag_x64.exe')
$profiles = Join-Path $base 'profiles'
if ($ProfileRun) {
    $previous = Join-Path $root $ProfileRun
    $profiles = Join-Path $previous 'profiles'
    if (!(Test-Path -LiteralPath $profiles -PathType Container)) { throw 'Missing previous diagnostic profile' }
    foreach ($dir in $previous, $profiles, "$profiles\DZWebView") {
        if ((Test-Path -LiteralPath $dir) -and ((Get-Item -LiteralPath $dir -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Linked profile: $dir"
        }
    }
    if (Get-CimInstance Win32_Process -Filter "Name='DayZDiag_x64.exe'" | Where-Object { $_.CommandLine -and $_.CommandLine.Contains($profiles) }) {
        throw 'Close the previous diagnostic client before reusing its profile'
    }
    if ((Test-Path -LiteralPath "$profiles\manual.txt") -ne [bool]$Manual) { throw 'Use the same manual mode for both runs' }
}
$mod = Join-Path $base '@DZWeb'
$pkg = Join-Path $mod 'Addons'
$mission = Join-Path $base 'WebView.ChernarusPlus'
if (Test-Path -LiteralPath $base) { throw 'Choose a new trial number' }
foreach ($path in @($project, "$project\workspace", $root, $cwd, "$root\tmp", "$root\roaming", "$root\local")) {
    if ((Test-Path -LiteralPath $path) -and ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Linked working path: $path"
    }
}

New-Item -ItemType Directory -Force -Path $cwd, "$root\tmp", "$root\roaming", "$root\local", $profiles, $pkg, $mission | Out-Null
foreach ($name in 'Addons', 'dta', 'sakhal', 'nasdara', 'EmptySteamDepot') {
    $res = Join-Path $game.DirectoryName $name
    $dest = Join-Path $cwd $name
    if (!(Test-Path -LiteralPath $res)) { continue }
    if (Test-Path -LiteralPath $dest) {
        $link = Get-Item -LiteralPath $dest
        if ($link.LinkType -ne 'Junction' -or @($link.Target)[0] -ne $res) { throw "Unexpected DayZ link: $dest" }
    }
    else {
        New-Item -ItemType Junction -Path $dest -Target $res | Out-Null
    }
}
foreach ($file in 'steam_appid.txt', 'dayz.gproj', 'DayZSetting.xml') {
    $dest = Join-Path $cwd $file
    if (!(Test-Path -LiteralPath $dest)) {
        Copy-Item -LiteralPath (Join-Path $game.DirectoryName $file) -Destination $dest
    }
}
$entry = @{ Local='init.c'; Remote='Remote.c'; Image='RemoteImage.c' }[$Scenario]
Copy-Item -LiteralPath "$PSScriptRoot\$entry" -Destination "$mission\init.c"
if ($RemotePort -ne 18647 -and $Scenario -eq 'Remote') {
    $code = [IO.File]::ReadAllText("$mission\init.c")
    [IO.File]::WriteAllText("$mission\init.c", $code.Replace('127.0.0.1:18647', "127.0.0.1:$RemotePort"))
}
if ($Manual -and !$ProfileRun) { New-Item -ItemType File -Path "$profiles\manual.txt" | Out-Null }
foreach ($name in 'DZWebView', 'DZWebViewDemo') {
    Copy-Item -LiteralPath "$project\dist\@DZWebView\Addons\$name.pbo" -Destination $pkg
}

$vars = 'TEMP','TMP','LOCALAPPDATA','APPDATA'
$old = @{}
foreach ($key in $vars) { $old[$key] = [Environment]::GetEnvironmentVariable($key, 'Process') }
$env:TEMP = $env:TMP = "$root\tmp"
$env:LOCALAPPDATA = "$root\local"
$env:APPDATA = "$root\roaming"
try {
    # Only the isolated copy gets extra event logging.
    if ($TraceUI -or $PackCore) {
        $console = Get-Item -LiteralPath $PboConsole
        $stage = New-Item -ItemType Directory -Path "$base\stage"
        Copy-Item -LiteralPath $console.FullName, (Join-Path $console.DirectoryName 'PBOLib.DLL') -Destination $base
        Copy-Item -LiteralPath "$project\source\DZWebView" -Destination $stage.FullName -Recurse
        $script = Join-Path $stage.FullName 'DZWebView\Scripts\3_Game\DZWebView.c'
        $code = [IO.File]::ReadAllText($script)
        if ($TraceUI) {
            foreach ($eventName in 'OnMouseButtonDown','OnMouseButtonUp','OnClick','OnFocus','OnFocusLost','OnKeyDown','OnChange') {
                $code = $code -replace ("(override bool " + $eventName + "\([^)]*\)\s*\{)"), ('$1' + [Environment]::NewLine + '        PrintFormat("[DZWTEST] ' + $eventName + ' w=%1 at=%2,%3",w,x,y);')
            }
            [IO.File]::WriteAllText($script, $code)
        }
        Set-Content -LiteralPath (Join-Path "$base\stage\DZWebView" '$PBOPREFIX$') -Value 'DZWebView' -Encoding ASCII -NoNewline
        & "$base\$($console.Name)" -pack "$base\stage\DZWebView" "$base\DZWebView.pbo" | Out-Null
        if ($LASTEXITCODE -ne 0) { throw 'Cannot pack diagnostic core' }
        Copy-Item -LiteralPath "$base\DZWebView.pbo" -Destination $pkg -Force
    }

    $flags = @("-profiles=$profiles","-mod=$mod","-mission=$mission",'-name=DZWDebug','-doLogs','-nosplash','-skipIntro','-noPause','-noCrashDialog','-window',"-x=$Width","-y=$Height")
    $p = Start-Process -FilePath $game.FullName -ArgumentList (($flags | ForEach-Object { '"' + $_ + '"' }) -join ' ') -WorkingDirectory $cwd -PassThru -WindowStyle Hidden
    $p.Id | Set-Content -LiteralPath "$base\process.pid"
    "trial=$Run process=$($p.Id) time=$(Get-Date -Format o)"
}
finally {
    foreach ($key in $vars) { [Environment]::SetEnvironmentVariable($key, $old[$key], 'Process') }
}

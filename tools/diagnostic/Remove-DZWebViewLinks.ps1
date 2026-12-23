# Detach only the five known resource junctions. Never recurse into the game.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$DayZPath)

$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$root = Join-Path $project 'workspace\diagnostic'
$cwd = Join-Path $root 'run'
$game = Get-Item -LiteralPath (Join-Path $DayZPath 'DayZDiag_x64.exe')
foreach ($path in @($project, "$project\workspace", $root, $cwd)) {
    if (!(Test-Path -LiteralPath $path)) { return }
    if ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Linked working path: $path"
    }
}
if (Get-CimInstance Win32_Process -Filter "Name = 'DayZDiag_x64.exe'" | Where-Object { $_.CommandLine -and $_.CommandLine.Contains($root) }) {
    throw 'Close the project diagnostic client first'
}
foreach ($name in 'Addons', 'dta', 'sakhal', 'nasdara', 'EmptySteamDepot') {
    $path = Join-Path $cwd $name
    if (!(Test-Path -LiteralPath $path)) { continue }
    $link = Get-Item -LiteralPath $path
    $target = Join-Path $game.DirectoryName $name
    if ($link.FullName -ne $path -or $link.Parent.FullName -ne $cwd -or $link.LinkType -ne 'Junction' -or @($link.Target)[0] -ne $target) {
        throw "Unexpected path or target: $path"
    }
    [IO.Directory]::Delete($link.FullName, $false)
    "Detached $path"
}

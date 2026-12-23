# Install the complete dayz-ui-panel skill. Existing installations are never overwritten.
[CmdletBinding(DefaultParameterSetName = 'User')]
param(
    [Parameter(ParameterSetName = 'User')]
    [string]$SkillsRoot,

    [Parameter(Mandatory, ParameterSetName = 'Project')]
    [string]$ProjectRoot
)

$ErrorActionPreference = 'Stop'
$source = Join-Path (Split-Path -Parent $PSScriptRoot) 'skills/dayz-ui-panel'
if (!(Test-Path -LiteralPath "$source/SKILL.md" -PathType Leaf)) {
    throw 'Run this script from a complete DZWebView checkout or ZIP.'
}

if ($PSCmdlet.ParameterSetName -eq 'Project') {
    $project = Get-Item -LiteralPath $ProjectRoot
    if (!$project.PSIsContainer) { throw 'ProjectRoot must point to a project directory.' }
    $SkillsRoot = Join-Path $project.FullName '.agents/skills'
}
elseif (!$SkillsRoot) {
    $codexHome = $env:CODEX_HOME
    if (!$codexHome) { $codexHome = Join-Path $HOME '.codex' }
    $SkillsRoot = Join-Path $codexHome 'skills'
}

$destination = Join-Path $SkillsRoot 'dayz-ui-panel'
if (Test-Path -LiteralPath $destination) {
    throw "Existing skill kept at $destination. To update, move it outside skill discovery directories first."
}

New-Item -ItemType Directory -Path $SkillsRoot -Force | Out-Null
Copy-Item -LiteralPath $source -Destination $destination -Recurse
Write-Output "Installed dayz-ui-panel at $destination"
Write-Output 'Restart Codex and open a new chat. Invoke with $dayz-ui-panel.'

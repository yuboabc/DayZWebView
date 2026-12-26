# Export the current Enforce declarations, with the examples maintained in docs/API.md.
$root = Split-Path -Parent $PSScriptRoot
$source = 'source/DZWebView/Scripts/3_Game/DZWebView.c'
$canvasSource = 'source/DZWebView/Scripts/3_Game/DZWebCanvas.c'
$lines = [IO.File]::ReadAllLines((Join-Path $root $source))
$reference = [IO.File]::ReadAllText("$root\docs\API.md").Replace("`r", '')
$notes = @{}
$pattern = '(?m)^### `([^`\n]+)`\n\n([^\n]+)\n\n```cpp\n([^\n]+)\n```'
foreach ($item in [regex]::Matches($reference, $pattern)) {
    $notes[$item.Groups[1].Value] = $item
}

$result = [ordered]@{
    class = 'DZWebView'
    language = 'Enforce Script'
    module = '3_Game'
    source = $source
    event = [ordered]@{
        class = 'DZWebEvent'
        callback = 'void OnAction(DZWebEvent e)'
        fields = @()
        types = @('click', 'input', 'change', 'focus', 'blur', 'submit', 'toggle')
    }
    urlCallback = 'void OnPageLoaded(bool success, string reason)'
    lifecycle = @()
    methods = @()
    canvas = [ordered]@{
        class = 'DZWebCanvas'
        source = $canvasSource
        accessor = 'GetCanvas'
        methods = @()
    }
    internalHooks = @()
}

function Get-DZWebViewMethodEntry([string]$line, [int]$lineNumber, [bool]$clientOnly) {
    # Public methods use one declaration line. Skip static and protected helpers.
    if ($line -notmatch '^    ((?:override )?([\w<>]+) (~?\w+)\((.*)\))$') { return }
    $signature = $Matches[1]
    $name = $Matches[3]
    $parameters = $Matches[4]
    $entry = [ordered]@{
        name = $name
        signature = $signature
        returnType = $Matches[2]
        parameters = @()
        line = $lineNumber
    }
    foreach ($parameter in ($parameters -split ', ')) {
        if (!$parameter) { continue }
        $type, $declaration = $parameter -split ' ', 2
        $parts = $declaration -split ' = ', 2
        $inputParam = [ordered]@{ name = $parts[0]; type = $type }
        if ($parts.Length -gt 1) { $inputParam.defaultExpression = $parts[1] }
        $entry.parameters += $inputParam
    }
    if ($clientOnly) { $entry.clientOnly = $true }
    if ($notes.ContainsKey($signature)) {
        $entry.description = $notes[$signature].Groups[2].Value
        $entry.example = $notes[$signature].Groups[3].Value
    }
    return $entry
}

$inEvent = $false
$clientOnly = $false
for ($i = 0; $i -lt $lines.Length; $i++) {
    $line = $lines[$i]
    if ($line -eq '#ifndef SERVER') { $clientOnly = $true }
    if ($line -eq '#endif') { $clientOnly = $false }
    if ($line -eq 'class DZWebEvent') { $inEvent = $true }
    if ($line -eq '}') { $inEvent = $false }
    if ($inEvent -and $line -match '^    (\w+) (\w+);$') {
        $result.event.fields += [ordered]@{ name = $Matches[2]; type = $Matches[1] }
    }

    $entry = Get-DZWebViewMethodEntry $line ($i + 1) $clientOnly
    if (!$entry) { continue }
    if ($entry.signature.StartsWith('override ') -or $entry.name -in 'FinishRequest', 'DragScrollbar', 'DragPlayerPreview') {
        $result.internalHooks += $entry
    } elseif ($entry.name -in 'DZWebView', '~DZWebView') {
        $result.lifecycle += $entry
    } else {
        $result.methods += $entry
    }
}
$canvasLines = [IO.File]::ReadAllLines((Join-Path $root $canvasSource))
for ($i = 0; $i -lt $canvasLines.Length; $i++) {
    $entry = Get-DZWebViewMethodEntry $canvasLines[$i] ($i + 1) $false
    if ($entry -and $entry.name -notin 'DZWebCanvas', 'Paint') {
        $result.canvas.methods += $entry
    }
}
$result | ConvertTo-Json -Depth 8

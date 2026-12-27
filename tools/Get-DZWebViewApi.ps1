# Export the current Enforce declarations, with the examples maintained in docs/API.md.
$root = Split-Path -Parent $PSScriptRoot
$source = 'source/DZWebView/Scripts/3_Game/DZWebView.c'
$canvasSource = 'source/DZWebView/Scripts/3_Game/DZWebCanvas.c'
$videoSource = 'source/DZWebView/Scripts/3_Game/DZWebVideo.c'
$lines = [IO.File]::ReadAllLines((Join-Path $root $source))
$reference = [IO.File]::ReadAllText("$root\docs\API.md").Replace("`r", '')
$notes = @{}
$videoNotes = @{}
$videoStart = $reference.IndexOf('## 视频接口')
$videoEnd = $reference.IndexOf('## 画布接口')
$pattern = '(?m)^### `([^`\n]+)`\n\n([^\n]+)\n\n```cpp\n([^\n]+)\n```'
foreach ($item in [regex]::Matches($reference, $pattern)) {
    $signature = $item.Groups[1].Value
    if ($item.Index -gt $videoStart -and $item.Index -lt $videoEnd -and !$signature.StartsWith('DZWebVideo GetVideo(')) {
        $videoNotes[$signature] = $item
    } else {
        $notes[$signature] = $item
    }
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
    video = [ordered]@{
        class = 'DZWebVideo'
        source = $videoSource
        accessor = 'GetVideo'
        timeUnit = 'milliseconds'
        callback = 'void OnVideo(DZWebVideo player, string name)'
        events = @('loaded','play','pause','stop','seeked','ended','waiting','canplay','error')
        methods = @()
    }
    internalHooks = @()
}

function Get-DZWebViewMethodEntry([string]$line, [int]$lineNumber, [bool]$clientOnly, [hashtable]$examples = $notes) {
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
    if ($examples.ContainsKey($signature)) {
        $entry.description = $examples[$signature].Groups[2].Value
        $entry.example = $examples[$signature].Groups[3].Value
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
$videoLines = [IO.File]::ReadAllLines((Join-Path $root $videoSource))
for ($i = 0; $i -lt $videoLines.Length; $i++) {
    $declaration = $videoLines[$i] -replace ' \{.*\}$', ''
    $entry = Get-DZWebViewMethodEntry $declaration ($i + 1) $true $videoNotes
    if ($entry -and $entry.name -notin 'Configure', 'SelectSource', 'Paint', 'Tick', 'Hide', 'Release', 'Dispose') {
        $result.video.methods += $entry
    }
}
$result | ConvertTo-Json -Depth 8

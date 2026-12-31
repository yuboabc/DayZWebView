# Full build uses PBOConsole and matching PBOLib.DLL. -SdkOnly leaves the runtime intact.
[CmdletBinding(DefaultParameterSetName = 'Runtime')]
param(
    [Parameter(Mandatory, ParameterSetName = 'Runtime')][string]$PboConsole,
    [Parameter(Mandatory, ParameterSetName = 'Sdk')][switch]$SdkOnly
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$workspace = Join-Path $root 'workspace'
$dist = Join-Path $root 'dist'
$docs = Join-Path $root 'docs'
$mod = Join-Path $dist '@DZWebView'
$modCpp = Join-Path $root 'source\DZWebView\mod.cpp'
$addons = Join-Path $mod 'Addons'
$daily = Join-Path $dist '@DailyCheckIn'
$dailyAddons = Join-Path $daily 'Addons'
$fonts = Join-Path $dist '@DZFonts'
$fontAddons = Join-Path $fonts 'Addons'
$packages = @('DZWebView', 'DZWebViewDemo', 'DailyCheckIn', 'DZFonts')
$deliverables = @('DZWebView-Remote.zip', 'DZWebView-SDK.zip', 'DZWebView-Docs.zip', 'DZWebView-AI.md')
$outputPaths = @($root, $workspace, $docs, "$docs\api.json", "$root\DZWebView-AI.md", $dist)
if (!$SdkOnly) {
    $console = Get-Item -LiteralPath $PboConsole
    $library = Get-Item -LiteralPath (Join-Path $console.DirectoryName 'PBOLib.DLL')
    $deliverables += @('DZWebView.zip', 'DailyCheckIn.zip', 'DZFonts.zip')
    $outputPaths += @($fonts, $fontAddons, "$fontAddons\DZFonts.pbo")
    $outputPaths += @($daily, $dailyAddons, "$dailyAddons\DailyCheckIn.pbo")
    $outputPaths += @($mod, $addons, "$mod\mod.cpp", "$mod\INSTALL.txt", "$addons\DZWebView.pbo", "$addons\DZWebViewDemo.pbo")
}
foreach ($name in $deliverables) { $outputPaths += Join-Path $dist $name }
foreach ($path in $outputPaths) {
    if ((Test-Path -LiteralPath $path) -and ((Get-Item -LiteralPath $path -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Linked output path: $path"
    }
}

$stage = Join-Path $workspace ('pack-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage, $dist -Force | Out-Null
$previousTemp = $env:TEMP
$previousTmp = $env:TMP
$env:TEMP = $env:TMP = $stage
Push-Location -LiteralPath $stage
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $inputs = Get-ChildItem -LiteralPath "$root\source" -File -Recurse | Where-Object {
        $_.Extension -in '.cpp', '.c', '.layout', '.html', '.css', '.xml', '.paa', '.fnt', '.edds', '.png', '.mp4', '.srt' -or $_.Name -in '$PBOPREFIX$', 'stringtable.csv'
    }
    if (!$SdkOnly) {
        New-Item -ItemType Directory -Path $addons, $dailyAddons, $fontAddons -Force | Out-Null
        Copy-Item -LiteralPath $console.FullName, $library.FullName -Destination $stage
        foreach ($file in $inputs) {
            # DayZ reads mod.cpp beside Addons when building the loaded mods list.
            if ($file.Extension -eq '.png' -or $file.FullName -eq $modCpp) { continue }
            $relative = $file.FullName.Substring("$root\source\".Length)
            $target = Join-Path $stage $relative
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
            Copy-Item -LiteralPath $file.FullName -Destination $target
        }
        foreach ($name in $packages) {
            $prefixFile = Join-Path "$stage\$name" '$PBOPREFIX$'
            $prefix = (Get-Content -LiteralPath $prefixFile -Raw).Trim()
            if ($prefix -ne $name) { throw "Unexpected PBO prefix for $name" }
            Set-Content -LiteralPath $prefixFile -Value $prefix -Encoding ASCII -NoNewline
            & "$stage\$($console.Name)" -pack "$stage\$name" "$stage\$name.pbo" | Out-Null
            if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath "$stage\$name.pbo")) { throw "Pack failed for $name" }
        }

        # The optional font is distributed separately from both UI bundles.
        foreach ($bundle in 'DZWebView','DailyCheckIn','DZFonts') {
            $files = @('DZWebView', 'DZWebViewDemo')
            if ($bundle -eq 'DailyCheckIn') { $files = @('DZWebView','DailyCheckIn') }
            if ($bundle -eq 'DZFonts') { $files = @('DZFonts') }
            $runtime = [IO.Compression.ZipFile]::Open("$stage\$bundle.zip", 'Create')
            try {
                foreach ($name in $files) {
                    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($runtime, "$stage\$name.pbo", "@$bundle/Addons/$name.pbo") | Out-Null
                }
                if ($bundle -eq 'DZWebView') {
                    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($runtime, $modCpp, '@DZWebView/mod.cpp') | Out-Null
                }
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($runtime, "$root\INSTALL.txt", "@$bundle/INSTALL.txt") | Out-Null
            }
            finally { $runtime.Dispose() }
        }
    }

    # Assemble the same source chapters for the portable AI reference.
    $chapters = 'START','PROJECT_STRUCTURE','API','HTML','EVENTS','CSS','ANIMATION','RENDERING','REMOTE','DAILY_CHECK_IN','TROUBLESHOOTING'
    $examples = Get-ChildItem -LiteralPath "$docs\examples\FieldPanel" -Recurse -File | Sort-Object FullName
    $sections = foreach ($chapter in $chapters) {
        $chapterText = [IO.File]::ReadAllText("$docs\$chapter.md").TrimEnd()
        $chapterText -replace '\[([^\]\r\n]+)\]\((?:REMOTE\.md(?:#[^)]*)?|examples/FieldPanel/|\.\./tools/remote/)\)', '$1'
    }
    $sections += '# FieldPanel'
    foreach ($file in $examples) {
        $relative = $file.FullName.Substring("$docs\examples\".Length).Replace('\', '/')
        $language = $file.Extension.TrimStart('.')
        if ($language -eq 'c') { $language = 'cpp' }
        $sections += "## $relative`n`n" + '```' + $language + "`n" + [IO.File]::ReadAllText($file.FullName).TrimEnd() + "`n" + '```'
    }
    [IO.File]::WriteAllText("$stage\DZWebView-AI.md", ($sections -join "`n`n") + "`n")
    $api = & "$root\tools\Get-DZWebViewApi.ps1"
    [IO.File]::WriteAllText("$stage\api.json", $api + "`n")

    $manual = @(Get-ChildItem -LiteralPath $docs -File -Filter '*.md') + $examples
    $media = Get-ChildItem -LiteralPath "$docs\media" -File | Where-Object { $_.Extension -in '.png','.mp4','.webp' }
    $skillFiles = Get-ChildItem -LiteralPath "$root\skills\dayz-ui-panel" -File -Recurse | Where-Object {
        $_.Extension -in '.md','.yaml','.py','.txt','.pbo','.cpp','.c','.layout','.css','.html','.png','.jpg','.webp','.paa','.mp4','.srt' -or
        $_.Name -in '$PBOPREFIX$', 'api.json', 'actions.json'
    }
    $runtimeFiles = Get-Item -LiteralPath "$root\runtime\@DZWebView\Addons\DZWebView.pbo", "$root\runtime\@DZWebView\Addons\DZWebViewDemo.pbo", "$root\runtime\@DailyCheckIn\Addons\DailyCheckIn.pbo", "$root\runtime\@DZWebView\INSTALL.txt"
    $scripts = Get-ChildItem -LiteralPath "$root\tools" -Recurse -File | Where-Object { $_.Extension -in '.c', '.ps1', '.py' }
    $projectFiles = Get-Item -Force -LiteralPath "$root\README.md", "$root\INSTALL.txt", "$root\build.ps1", "$root\source\DailyCheckIn\README.md", "$root\.gitignore", "$root\.gitattributes", "$root\llms.txt"
    $remoteFiles = Get-ChildItem -LiteralPath "$root\tools\remote\gui" -Recurse -File | Where-Object {
        $_.Extension -in '.html', '.css', '.png', '.paa', '.jpg', '.jpeg', '.webp', '.mp4' -or $_.Name -eq 'actions.json'
    }
    $remoteSetup = Get-Item -LiteralPath "$root\tools\remote\requirements.txt", "$root\tools\remote\README.md"
    $web = [IO.Compression.ZipFile]::Open("$stage\DZWebView-Remote.zip", 'Create')
    try {
        foreach ($file in @($remoteFiles) + $remoteSetup + (Get-ChildItem -LiteralPath "$root\tools\remote" -Filter '*.py' -File)) {
            $relative = $file.FullName.Substring("$root\tools\remote\".Length).Replace('\', '/')
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($web, $file.FullName, "DZWebView-Remote/$relative") | Out-Null
        }
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($web, "$docs\REMOTE.md", 'DZWebView-Remote/REMOTE.md') | Out-Null
    }
    finally { $web.Dispose() }
    foreach ($kind in 'Docs', 'SDK') {
        $files = $manual
        if ($kind -eq 'SDK') {
            $files += $inputs + $scripts + $projectFiles + $remoteFiles + $remoteSetup + $media + $skillFiles + $runtimeFiles
        }
        $zip = [IO.Compression.ZipFile]::Open("$stage\DZWebView-$kind.zip", 'Create')
        try {
            if ($kind -eq 'SDK') {
                $runtimeModCpp = $modCpp
                if ($SdkOnly) { $runtimeModCpp = "$root\runtime\@DZWebView\mod.cpp" }
                if (Test-Path -LiteralPath $runtimeModCpp) {
                    [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $runtimeModCpp, 'dz-webview/runtime/@DZWebView/mod.cpp') | Out-Null
                }
                $fontPbo = "$root\runtime\@DZFonts\Addons\DZFonts.pbo"
                if (!$SdkOnly) { $fontPbo = "$stage\DZFonts.pbo" }
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $fontPbo, 'dz-webview/runtime/@DZFonts/Addons/DZFonts.pbo') | Out-Null
            }
            foreach ($file in $files) {
                $relative = $file.FullName.Substring($root.Length + 1).Replace('\', '/')
                # The small Docs archive describes SDK paths without linking to missing files.
                if ($kind -eq 'Docs' -and $file.Name -in 'DIAGNOSTICS.md','PROJECT_STRUCTURE.md') {
                    $doc = [IO.File]::ReadAllText($file.FullName)
                    $doc = $doc -replace '\[([^\]]+)\]\((?:\.\./|media/)([^)]+)\)', '$1 ($2)'
                    $from = Join-Path $stage $file.Name
                    [IO.File]::WriteAllText($from, $doc)
                }
                else { $from = $file.FullName }
                if (!$SdkOnly -and $file.Extension -eq '.pbo') { $from = Join-Path $stage $file.Name }
                if ($relative -eq 'skills/dayz-ui-panel/references/api.json') { $from = "$stage\api.json" }
                if ($relative -eq 'runtime/@DZWebView/INSTALL.txt') { $from = "$root\INSTALL.txt" }
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $from, "dz-webview/$relative") | Out-Null
            }
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, "$stage\api.json", 'dz-webview/docs/api.json') | Out-Null
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, "$stage\DZWebView-AI.md", 'dz-webview/DZWebView-AI.md') | Out-Null
        }
        finally { $zip.Dispose() }
    }

    if (!$SdkOnly) {
        foreach ($name in $packages) {
            $destination = $addons
            if ($name -eq 'DZFonts') { $destination = $fontAddons }
            if ($name -eq 'DailyCheckIn') { $destination = $dailyAddons }
            Copy-Item -LiteralPath "$stage\$name.pbo" -Destination $destination -Force
        }
        Copy-Item -LiteralPath $modCpp, "$root\INSTALL.txt" -Destination $mod -Force
    }
    Copy-Item -LiteralPath "$stage\api.json" -Destination "$docs\api.json" -Force
    Copy-Item -LiteralPath "$stage\DZWebView-AI.md" -Destination "$root\DZWebView-AI.md" -Force
    foreach ($name in $deliverables) {
        Copy-Item -LiteralPath "$stage\$name" -Destination "$dist\$name" -Force
        Get-Item -LiteralPath "$dist\$name" | Select-Object Name, Length
    }
}
finally {
    Pop-Location
    $env:TEMP = $previousTemp
    $env:TMP = $previousTmp
    $tempDir = Get-Item -LiteralPath $stage
    if ($tempDir.Parent.FullName -eq $workspace -and $tempDir.Name -match '^pack-[0-9a-f]{32}$' -and !($tempDir.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        Remove-Item -LiteralPath $tempDir.FullName -Recurse -Force
    }
}

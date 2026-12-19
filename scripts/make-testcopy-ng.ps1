# Legt die Next-Gen-Testkopie $env:FTR_WORK\Fallout4-B an. Das Original wird nur gelesen.
# Große Spieldaten sind Hardlinks, darum nie in diese Dateien schreiben. Wiederholen ist gefahrlos.
$ErrorActionPreference = 'Stop'

$Original = "$env:FTR_GAME_DIR"
if (-not $Original -or -not (Test-Path "$Original\Fallout4.exe")) { throw 'FTR_GAME_DIR zeigt nicht auf die Spielinstallation.' }
$Game     = "$env:FTR_WORK\Fallout4-B"
$Version  = '1-11-240-0'
$Root     = Split-Path $PSScriptRoot
# Python: FTR_PYTHON, sonst python aus dem PATH (der Store-Platzhalter reicht nicht)
$Python   = if ($env:FTR_PYTHON) { $env:FTR_PYTHON } else { 'python' }
$Link     = '.ba2', '.esm', '.esl', '.bk2', '.bik'
# Fremde Mods der echten Installation stören den Test
$Skip     = '^(winmm[.]dll|f4se_.*|Data.F4SE.*|Data.*[.]esp)$'

Get-ChildItem $Original -Recurse -File | ForEach-Object {
    $rel = $_.FullName.Substring($Original.Length + 1)
    if ($rel -match $Skip) { return }
    $dst = Join-Path $Game $rel
    if (Test-Path -LiteralPath $dst) { return }
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    if ($Link -contains $_.Extension.ToLower()) {
        New-Item -ItemType HardLink -Path $dst -Target $_.FullName | Out-Null
    } else {
        Copy-Item -LiteralPath $_.FullName -Destination $dst
    }
}

$plugins = Join-Path $Game 'Data\F4SE\Plugins\FalloutTogether'
New-Item -ItemType Directory -Force $plugins | Out-Null
& $Python -I (Join-Path $Root 'Tools\port\make_offsets.py') --ids (Join-Path $Root 'data\ids-1.10.163.csv') --manual (Join-Path $Root "data\final-$Version.csv") --out (Join-Path $plugins "offsets-$Version.bin")
if ($LASTEXITCODE) { throw 'make_offsets.py ist fehlgeschlagen.' }
Write-Host ('Testkopie: ' + (Get-Item "$Game\Fallout4.exe").VersionInfo.FileVersion)

param([Parameter(Mandatory)][string]$GameRoot, [switch]$Uninstall, [string]$Shortcuts)
# Puts the test build into a Remake copy that has UE4SS, or takes it out. Only ue4ss\Mods\CombatShortcuts is touched;
# its log and shortcuts.txt are copied to build\logs first. -Shortcuts FILE starts it with those sets. Refuses while the game runs.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$mods = Join-Path $GameRoot 'End\Binaries\Win64\ue4ss\Mods'
if (-not (Test-Path -LiteralPath $mods)) { throw "No UE4SS in $GameRoot" }
if (Get-Process -Name 'ff7remake_' -ErrorAction SilentlyContinue) { throw 'Remake is running: close it first' }
$to = Join-Path $mods 'CombatShortcuts'
if (Test-Path -LiteralPath $to) {
    $log = Join-Path $to 'Scripts\CombatShortcuts.log'
    if (Test-Path -LiteralPath $log) {
        New-Item -ItemType Directory -Force "$root\build\logs" | Out-Null
        $stamp = Get-Date -Format yyyyMMdd-HHmmss
        Copy-Item -LiteralPath $log "$root\build\logs\$stamp.log"
        $saved = Join-Path $to 'Scripts\shortcuts.txt'
        if (Test-Path -LiteralPath $saved) { Copy-Item -LiteralPath $saved "$root\build\logs\$stamp-shortcuts.txt" }
    }
    Remove-Item -LiteralPath $to -Recurse -Force
}
if ($Uninstall) { "removed $to"; return }
Copy-Item -LiteralPath "$root\package\End\Binaries\Win64\ue4ss\Mods\CombatShortcuts" -Destination $mods -Recurse
Copy-Item -LiteralPath "$root\build\native\Release\CombatShortcuts.dll" -Destination "$to\Scripts"
if ($Shortcuts) { Copy-Item -LiteralPath $Shortcuts "$to\Scripts\shortcuts.txt" }
Get-ChildItem -LiteralPath $to -Recurse -File | ForEach-Object { "$($_.FullName.Substring($to.Length + 1)) $((Get-FileHash -LiteralPath $_.FullName).Hash.Substring(0, 16))" }

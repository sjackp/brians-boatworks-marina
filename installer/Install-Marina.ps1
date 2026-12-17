# Windows PowerShell 5.1. Installs only to the selected Vodka runner.
param([string]$Runner, [switch]$Check, [switch]$Undo, [switch]$Yes)
$ErrorActionPreference = 'Stop'

function Find-Runner {
    $config = Join-Path $env:APPDATA 'app.skuza.vodka/launcher-config.json'
    $suggestion = $null
    if (Test-Path -LiteralPath $config -PathType Leaf) {
        try {
            $exe = (Get-Content -LiteralPath $config -Raw | ConvertFrom-Json).paths.larpExe
            if ($exe) { $suggestion = Split-Path -Parent $exe }
        } catch { Write-Verbose 'Could not read the Vodka launcher settings.' }
    }
    Add-Type -AssemblyName System.Windows.Forms
    $picker = New-Object Windows.Forms.FolderBrowserDialog
    try {
        $picker.Description = 'Select your Vodka folder (the one containing vodka.exe).'
        $picker.ShowNewFolderButton = $false
        if ($suggestion -and [IO.File]::Exists((Join-Path $suggestion 'vodka.exe'))) {
            $picker.SelectedPath = $suggestion
        }
        if ($picker.ShowDialog() -eq 'OK') { $picker.SelectedPath }
    } finally { $picker.Dispose() }
}

function Safe-Path($root, $relative) {
    if ($relative -notmatch '^[a-z0-9_.-]+(/[a-z0-9_.-]+)*$' -or
        $relative -match '(^|/)\.{1,2}(/|$)|\.rpf($|[./])') {
        throw "Invalid package path: $relative"
    }
    $path = $root
    foreach ($part in $relative.Split('/')) {
        $path = Join-Path $path $part
        $item = Get-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue
        if ($item -and ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Linked path: $path"
        }
    }
    $path
}

function File-Hash($path) {
    (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}

# Swap the file entry so a hard link to an older DLL is never modified in place.
function Copy-Safe($from, $to, [switch]$AddOnly) {
    $parent = [IO.Path]::GetDirectoryName($to)
    [IO.Directory]::CreateDirectory($parent) | Out-Null
    $temp = Join-Path $parent ('.marina-' + [guid]::NewGuid().ToString('N') + '.tmp')
    try {
        [IO.File]::Copy($from, $temp, $false)
        if (!$AddOnly -and [IO.File]::Exists($to)) { [IO.File]::Replace($temp, $to, [NullString]::Value) }
        else { [IO.File]::Move($temp, $to) }
    } finally {
        if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) }
    }
}

function Approve($question) {
    $Yes -or ((Read-Host "$question Type YES to continue") -ieq 'YES')
}

function Undo-Install($backupBase, $package, $allowed) {
    $record = Get-ChildItem -LiteralPath $backupBase -Directory |
        Where-Object Name -Match '^\d{8}-\d{6}-[a-f0-9]{8}$' |
        Sort-Object CreationTimeUtc,Name -Descending |
        Where-Object { Test-Path -LiteralPath (Safe-Path $backupBase "$($_.Name)/files.json") -PathType Leaf } |
        Select-Object -First 1
    if (!$record) { throw 'No completed Marina installation to undo.' }
    $recordPath = Safe-Path $backupBase "$($record.Name)/files.json"
    $undone = Safe-Path $backupBase "$($record.Name)/undone.json"
    $entries = @(Get-Content -LiteralPath $recordPath -Raw -Encoding UTF8 | ConvertFrom-Json | ForEach-Object { $_ })
    if (!$entries.Count) { throw 'Empty install record.' }
    $tracked = @{}
    $changes = @()
    foreach ($entry in $entries) {
        if (!$allowed.ContainsKey($entry.path) -or $tracked.ContainsKey($entry.path) -or
            $entry.installed -ne $allowed[$entry.path] -or ($entry.before -and $entry.before -notmatch '^[a-f0-9]{64}$')) {
            throw 'Install record does not match this installer. Use the ZIP that made the backup.'
        }
        $tracked[$entry.path] = $true
        $target = Safe-Path $Runner $entry.path
        $original = Safe-Path $record.FullName $entry.path
        if ($entry.before -and (![IO.File]::Exists($original) -or (File-Hash $original) -ne $entry.before)) {
            throw "Backup missing or damaged: $($entry.path)"
        }
        [string]$current = if ([IO.File]::Exists($target)) { File-Hash $target }
        if ([IO.Directory]::Exists($target) -or ($current -ne $entry.installed -and $current -ne $entry.before)) {
            throw "File changed after installation: $($entry.path). Undo stopped before writing any files."
        }
        if ($current -eq $entry.before) { continue }
        $changes += [pscustomobject]@{ path=$entry.path; target=$target; original=$original; before=$entry.before; installed=$entry.installed }
        $action = if ($entry.before) { 'RESTORE' } else { 'REMOVE ADDED FILE' }
        Write-Host "  $action  $($entry.path)"
    }
    if ($Check) { Write-Host 'Undo check passed. No files changed.'; return }
    if (!(Approve 'Undo the installation shown above?')) { Write-Host 'Undo cancelled. No files changed.'; return }
    $applied = New-Object Collections.Generic.List[object]
    try {
        foreach ($item in $changes) {
            if (![IO.File]::Exists($item.target) -or (File-Hash $item.target) -ne $item.installed) {
                throw "File changed during undo: $($item.path)"
            }
            if ($item.before) { Copy-Safe $item.original $item.target }
            else { [IO.File]::Delete($item.target) }
            $applied.Add($item)
            if ($item.before -and (File-Hash $item.target) -ne $item.before) { throw "Restore failed verification: $($item.path)" }
        }
        [IO.File]::Move($recordPath, $undone)
    } catch {
        for ($i = $applied.Count - 1; $i -ge 0; $i--) {
            $item = $applied[$i]
            try { Copy-Safe (Safe-Path $package $item.path) $item.target }
            catch { Write-Warning "Could not restore the installed copy of $($item.path): $($_.Exception.Message)" }
        }
        throw "Undo failed: $($_.Exception.Message). Backups are in $($record.FullName)"
    }
    Write-Host "Previous files restored. Backup retained in $($record.FullName)"
}

$lock = $null
try {
    if (!$Runner) { $Runner = Find-Runner }
    if (!$Runner) { Write-Host 'Installation cancelled.'; exit 0 }
    $Runner = (Resolve-Path -LiteralPath $Runner).ProviderPath
    if ($Runner -match '[\\/]AmericasLauncher([\\/]|$)') {
        throw 'Choose a separate standard Vodka installation. This installer does not modify AmericasLauncher-managed runners.'
    }
    $exe = Safe-Path $Runner 'vodka.exe'
    if (![IO.File]::Exists($exe)) { throw "Choose the folder containing vodka.exe. Selected: $Runner" }
    if (Get-Process vodka -ErrorAction SilentlyContinue) { throw 'Close Vodka and the game before installing.' }
    foreach ($legacy in @('mods/PersonalVessel.asi','NMVI-installed/marina/files.json','NMVI-installed/nmvi/files.json')) {
        if ([IO.File]::Exists((Safe-Path $Runner $legacy))) {
            throw 'An older Marina or NMVI installer is still active. Run its uninstall first (Marina, then NMVI), then rerun this installer.'
        }
    }

    $package = Safe-Path $PSScriptRoot 'payload'
    $manifest = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'payload.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    $plan = @()
    $seen = @{}
    $existingHook = $null
    if (!$Undo) {
        foreach ($path in @('mods/ViceHook.dll', 'ViceHook.dll')) {
            $hook = Safe-Path $Runner $path
            if (![IO.File]::Exists($hook)) { continue }
            $existingHook = $hook
            $version = $null
            try { $version = [Diagnostics.FileVersionInfo]::GetVersionInfo($hook).FileVersion }
            catch { Write-Verbose 'Could not read ViceHook file version metadata.' }
            if ($version) { Write-Host "Keeping existing ViceHook.dll at $path (file version $version)." }
            else { Write-Host "Keeping existing ViceHook.dll at $path. Could not identify its version." }
        }
    }
    foreach ($entry in $manifest.files) {
        if ($seen.ContainsKey($entry.path) -or $entry.sha256 -notmatch '^[a-f0-9]{64}$') {
            throw 'Invalid or duplicate file in package manifest.'
        }
        $seen[$entry.path] = $entry.sha256
        $source = Safe-Path $package $entry.path
        if (![IO.File]::Exists($source) -or (File-Hash $source) -ne $entry.sha256) {
            throw "Package file missing or damaged: $($entry.path). Extract the whole ZIP again."
        }
        $target = Safe-Path $Runner $entry.path
        if ([IO.Directory]::Exists($target)) { throw "Expected a file at $target" }
        if (!$Undo -and $existingHook -and ($entry.path -eq 'mods/ViceHook.dll' -or
            $entry.path.StartsWith('licenses/ViceHook-0.14.0/', [StringComparison]::OrdinalIgnoreCase))) { continue }
        [string]$before = if ([IO.File]::Exists($target)) { File-Hash $target }
        if (!$Undo -and $before -and $before -ne $entry.sha256 -and
            $entry.path -in @('vise.ini', 'vise-vfs.ini')) {
            Write-Host "Keeping existing settings in $($entry.path)."
            continue
        }
        if (!$Undo -and $before -ne $entry.sha256) {
            $plan += [pscustomobject]@{ path=$entry.path; source=$source; target=$target; before=$before; installed=$entry.sha256 }
        }
    }
    foreach ($required in @('xinput1_4.dll','vise_core.dll','mods/ViceHook.dll','mods/NMVI.asi','mods/brianmarina.asi','plugins/vise-vfs.asi')) {
        if (!$seen.ContainsKey($required)) { throw "Incomplete package: $required" }
    }
    Write-Host "Vodka folder: $Runner"
    $lockPath = Safe-Path $Runner 'Marina-Backups/install.lock'
    $backupBase = Split-Path -Parent $lockPath
    if ($Undo) {
        if (![IO.Directory]::Exists($backupBase)) { throw 'No Marina backup folder in this runner.' }
        if (!$Check) { $lock = [IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None') }
        Undo-Install $backupBase $package $seen
        exit 0
    }
    if (!$plan.Count) { Write-Host 'Marina and its dependencies are already installed.'; exit 0 }
    $loaderConflict = $false
    foreach ($item in $plan) {
        $action = if ($item.before) { 'BACK UP AND REPLACE' } else { 'ADD' }
        Write-Host "  $action  $($item.path)"
        if ($item.before -and $item.path -eq 'xinput1_4.dll') {
            $loaderConflict = $true
            $loader = switch ($item.before) {
                '3687ed47e6dbdac9430f1bbfda43fbc97ef4bc2eb1fdde5dfd39b360007a4ea6' { 'the official ViceHook 0.13.0 standalone loader' }
                '01b9eb29a6d9823165794c9eecd103701356ba28db911a54ce32e5ab664ebbda' { 'the official ViceHook 0.14.0 standalone loader' }
                default { 'a different loader that may be a custom ViceHook or VISE build' }
            }
            Write-Warning "VISE needs its own root xinput1_4.dll. The existing file is $loader. Replacing it changes which loader starts with Vodka. Undo can restore the original."
        }
    }
    if ($Check) { Write-Host "Check passed. $($plan.Count) files would be installed. No files changed."; exit 0 }
    if ($loaderConflict -and (Read-Host 'Replace the existing xinput1_4.dll with the VISE loader? Type YES to continue') -ine 'YES') {
        Write-Host 'Installation cancelled. No files changed.'
        exit 0
    }
    if (!(Approve 'Install the changes shown above?')) { Write-Host 'Installation cancelled. No files changed.'; exit 0 }

    [IO.Directory]::CreateDirectory($backupBase) | Out-Null
    $lock = [IO.File]::Open($lockPath, 'OpenOrCreate', 'ReadWrite', 'None')
    $backup = Join-Path $backupBase ((Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
    [IO.Directory]::CreateDirectory($backup) | Out-Null
    foreach ($item in $plan) {
        if ($item.before) {
            $original = Safe-Path $backup $item.path
            Copy-Safe $item.target $original
            if ((File-Hash $original) -ne $item.before) { throw "Backup verification failed: $($item.path)" }
        }
    }
    ConvertTo-Json -InputObject @($plan | Select-Object path,before,installed) | Set-Content -LiteralPath (Join-Path $backup 'pending.json') -Encoding UTF8
    $applied = New-Object Collections.Generic.List[object]
    try {
        foreach ($item in $plan) {
            [string]$current = if ([IO.File]::Exists($item.target)) { File-Hash $item.target }
            if ($current -ne $item.before) { throw "Runner file changed during installation: $($item.path)" }
            if ($item.path -eq 'mods/ViceHook.dll' -and [IO.File]::Exists((Safe-Path $Runner 'ViceHook.dll'))) {
                throw 'A ViceHook.dll appeared in the runner root during installation.'
            }
            Copy-Safe $item.source $item.target -AddOnly:(!$item.before)
            $applied.Add($item)
            if ((File-Hash $item.target) -ne $item.installed) { throw "Installed file failed verification: $($item.path)" }
        }
        [IO.File]::Move((Join-Path $backup 'pending.json'), (Join-Path $backup 'files.json'))
    } catch {
        for ($i = $applied.Count - 1; $i -ge 0; $i--) {
            $item = $applied[$i]
            try {
                if ($item.before) { Copy-Safe (Safe-Path $backup $item.path) $item.target }
                else { [IO.File]::Delete($item.target) }
            } catch { Write-Warning "Could not roll back $($item.path): $($_.Exception.Message)" }
        }
        throw "Install failed: $($_.Exception.Message). Backup files: $backup"
    }
    Write-Host 'Marina, NMVI and VISE 0.6.0 are installed. Launch Vodka normally.'
    Write-Host "Backup and install record: $backup"
} catch {
    Write-Host "Installation stopped: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
} finally {
    if ($lock) { $lock.Dispose() }
}

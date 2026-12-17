# Windows PowerShell 5.1. Installs only to the selected Vodka runner.
param([string]$Runner, [switch]$Check, [switch]$Undo, [switch]$Yes)
$ErrorActionPreference = 'Stop'
$viseReleases = 'https://github.com/letilav0/VISE/releases'
$viceHookReleases = 'https://github.com/0x000NULL/vicehook/releases'
$viceHookVersions = @{
    '9b435f17e553fa431327961f1673b3838f9caf12c49714b34029a0fd33cd3ee2' = '0.1.0'
    'ba0123aa4eeb9c6dc11f0a5864d8af26f2da8e8da6649bec1eae2dd69b02ec80' = '0.2.0'
    '068737807e3f01cc96bb34fc6aaede4d74f26557ef607dcc5355ce078e39aab8' = '0.3.0'
    '2e711999c30252f9b89c1d08c594db6b117650cb01f24e6a6bda2b07908edfc9' = '0.3.1'
    'a3baf57ebe495979ee49126096110a0f1bd1db4a056108f329834700ab0981c3' = '0.3.2'
    'c6e9af5eed1462cee1ee4cd086648869287497785a5ddd7ceb9e34a8d808770e' = '0.4.0'
    'd6ac27e0499e0d890aaaa472f610ef471f5fbc3597494dbae69de6dba922e868' = '0.5.0'
    '6b2a1ce4b299d6d0c012e007afc63cbc9e0bde237807f15c5b7e0c86d772c8f0' = '0.5.1'
    'd571aabb9c8a4484b10b4f12c00e023dba1fb975e47dbe9b6ac34bfc93e2c284' = '0.6.0'
    '81adb1532212907b597b9acc150198626749b0fdee0d7ed48809e774a687f86c' = '0.6.1'
    '09a195f4ca558cf93ac284f2efb161a5bd6958c11a4fde89c2e689f049151541' = '0.9.0'
    'c9ae4e5ced8bfedee8fc0d67368f4afb9c897617d7a53eb7aa0c94e45fbcf7ea' = '0.9.1'
    'cff9d6d2a8a3e9999db6e93fe8c7d5f8e27f4dbb9f1ccacd666eaac42fa960bf' = '0.10.0'
    '12ac223233cce38eee97a0dc7c6c48bf5e71544c02b370b1b7abf786e55c2e32' = '0.10.1'
    'c586a3315f80a2dfc5789ca1ea329fdd1f96e6852af6744dad48ea8e5dee64a1' = '0.11.0'
    '16746888a07ffd1794960957131b22395408c18358c8df1c7836c319b00e7f7d' = '0.12.0'
    '4bfb5c67614bfe3fec5e1b5da1c352cfd3c5c7eded48dd2e4204508f92c68402' = '0.13.0'
    'db1dd0e7248a0ffa6cf22029a7b07bd73363ca6309f4d92b6ab5569efecaf8bc' = '0.14.0'
    '48f5215d116c32734857488be31939f8078da29715a8c74aead255017aeb018b' = '0.14.2'
}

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

# The Windows xinput proxy sources are identical in VISE 0.6.0 and 0.7.1.
function Check-Dependencies {
    $core = Safe-Path $Runner 'vise_core.dll'
    $loader = Safe-Path $Runner 'xinput1_4.dll'
    $loaderHash = if ([IO.File]::Exists($loader)) { File-Hash $loader }
    if ($loaderHash -in @(
        '3687ed47e6dbdac9430f1bbfda43fbc97ef4bc2eb1fdde5dfd39b360007a4ea6',
        '01b9eb29a6d9823165794c9eecd103701356ba28db911a54ce32e5ab664ebbda',
        'ab9ffe23e04b0ccb582115e25ff0b53a6859db364ed009ac594131a973fb4a83'
    )) {
        throw "ViceHook's standalone xinput1_4.dll occupies the VISE loader slot. Reinstall the VISE loader yourself, then install only ViceHook's runtime DLL in mods. $viseReleases"
    }
    if (![IO.File]::Exists($core) -or !$loaderHash) {
        throw "Install VISE 0.6.0 or 0.7.1 (Windows x64 runner bundle) first. $viseReleases"
    }
    $coreHash = File-Hash $core
    $vise = switch ($coreHash) {
        '0584a537e36b110e58ff20eaba50b40647dcb3cb6a878596fda7d22ff1056145' { '0.6.0' }
        'f7773f6b41f012008325a9302d549e5e1e6465d2221fd6c7cbc540e8d0dd6688' { '0.7.1' }
    }
    if (!$vise) { throw "Unrecognized or unsupported VISE core. Use the official Windows x64 0.6.0 or 0.7.1 runner bundle. $viseReleases" }
    if ($loaderHash -notin @(
        'fa62bb04a4a504081a44ed9fe8e01d511fd8269d901040d8eb74477975e28ecb',
        '97cd3d0fd5914870e87814970fe469ccb1ce78a6ba43a357a30743767430e759'
    )) {
        throw "Unrecognized VISE loader. A ViceHook standalone loader may be in its place. Restore VISE's root xinput1_4.dll yourself. $viseReleases"
    }
    foreach ($profile in @('profiles/1.0.2.1.json','profiles/natives.1.0.2.1.json')) {
        if (![IO.File]::Exists((Safe-Path $Runner $profile))) {
            throw "Missing VISE Xbox 1.0.2.1 profile: $profile. Restore it from the official runner bundle. $viseReleases"
        }
    }
    Write-Host "Detected VISE $vise."
    $hook = Safe-Path $Runner 'mods/ViceHook.dll'
    if (![IO.File]::Exists($hook)) {
        throw "Install ViceHook 0.3.2 or newer by copying its runtime DLL into mods. Keep VISE's root xinput1_4.dll. $viceHookReleases"
    }
    $hookHash = File-Hash $hook
    $version = $viceHookVersions[$hookHash]
    if ($version -and [version]$version -lt [version]'0.3.2') {
        throw "ViceHook $version is too old. Install 0.3.2 or newer from $viceHookReleases"
    }
    if ($hookHash -in @(
        'bedbcc8e08b62104fda63f3154d6474edd25db8990d938e21e8f99c8fb7de7e0',
        'fbd1fa86871fd9fb96e3780b3f25f2befcbd055eba7c9b29b15fe53974108147'
    )) { throw "The DLL in mods is VISE's compatibility bridge. Install the actual ViceHook runtime in mods. $viceHookReleases" }
    if ($version) { Write-Host "Detected ViceHook $version in mods." }
    else { Write-Warning "Could not identify mods/ViceHook.dll by hash. It will be left alone. Confirm it is ViceHook 0.3.2 or newer. $viceHookReleases" }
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
    if (!$Undo) { Check-Dependencies }
    $installPaths = @(
        'mods/NMVI.asi', 'mods/brianmarina.asi', 'plugins/vise-vfs.asi', 'vise-vfs.ini',
        'scripts/nmvi_app_personal_vessel.png',
        'NativeUIVI-probe/stream/clients/marina/client.ini',
        'NativeUIVI-probe/stream/clients/marina/recipe.txt'
    )
    foreach ($entry in $manifest.files) {
        if ($seen.ContainsKey($entry.path) -or $entry.sha256 -notmatch '^[a-f0-9]{64}$') {
            throw 'Invalid or duplicate file in package manifest.'
        }
        if ($entry.path -notin $installPaths -and $entry.path -notmatch '^licenses/(NMVI|Brians-Boatworks)/[a-z0-9_.-]+\.(md|txt)$') {
            throw "Unexpected file in this Marina package: $($entry.path)"
        }
        $seen[$entry.path] = $entry.sha256
        $source = Safe-Path $package $entry.path
        if (![IO.File]::Exists($source) -or (File-Hash $source) -ne $entry.sha256) {
            throw "Package file missing or damaged: $($entry.path). Extract the whole ZIP again."
        }
        $target = Safe-Path $Runner $entry.path
        if ([IO.Directory]::Exists($target)) { throw "Expected a file at $target" }
        [string]$before = if ([IO.File]::Exists($target)) { File-Hash $target }
        if (!$Undo -and $before -ne $entry.sha256) {
            $plan += [pscustomobject]@{ path=$entry.path; source=$source; target=$target; before=$before; installed=$entry.sha256 }
        }
    }
    foreach ($required in $installPaths) {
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
    if (!$plan.Count) { Write-Host 'Marina and NMVI are already installed.'; exit 0 }
    foreach ($item in $plan) {
        $action = if ($item.before) { 'BACK UP AND REPLACE' } else { 'ADD' }
        Write-Host "  $action  $($item.path)"
        if ($item.path -eq 'plugins/vise-vfs.asi') {
            Write-Host '  NMVI replaces the VISE stream provider. Reinstall NMVI after updating VISE.'
        }
    }
    if ($Check) { Write-Host "Check passed. $($plan.Count) files would be installed. No files changed."; exit 0 }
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
    Write-Host 'Marina and NMVI are installed. Launch Vodka normally.'
    Write-Host "Backup and install record: $backup"
} catch {
    Write-Host "Installation stopped: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
} finally {
    if ($lock) { $lock.Dispose() }
}

param([Parameter(Mandatory)][string]$Vise,[Parameter(Mandatory)][string]$ViceHookSdk,[string]$Zig='zig',[Parameter(Mandatory)][string]$NmviSdk)
$ErrorActionPreference='Stop'
$dest = Join-Path $PSScriptRoot 'build'
[IO.Directory]::CreateDirectory($dest) | Out-Null
$env:ZIG_LOCAL_CACHE_DIR = Join-Path $dest 'cache'
$inc = @("-I$Vise/core/include","-I$Vise/sdk/include","-I$ViceHookSdk/inc")
function Build-Plugin($name, $options) {
    & $Zig c++ -target x86_64-windows-gnu -shared -O2 @options -o "$dest/$name"
    if ($LASTEXITCODE) { throw "Build failed for $name" }
    Get-FileHash -LiteralPath "$dest/$name"
}
$common = @('-std=c++17','-Wall','-Wextra','-Werror') + $inc
Build-Plugin 'PersonalVessel.asi' ($common + @("-I$NmviSdk","$PSScriptRoot/src/PersonalVessel.cpp","$ViceHookSdk/lib/ViceHook.lib",'-luser32'))

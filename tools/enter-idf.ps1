param([string]$Root='D:\esp\ap553')
$env:IDF_TOOLS_PATH=Join-Path $Root 'tools'
$env:PYTHONUTF8='1'
$env:IDF_CCACHE_ENABLE='1'
$env:CCACHE_DIR=Join-Path $Root 'cache'
$env:AP_ZIG=(Join-Path $Root 'zigpkg/ziglang/zig.exe').Replace('\','/')
$env:IDF_COMPONENT_STORAGE_URL='https://components-file.espressif.cn'
. (Join-Path $Root 'idf/export.ps1')
$env:PATH="$PSScriptRoot\win-host;$env:PATH"
$env:CC='cc'
$version=python "$env:IDF_PATH\tools\idf.py" --version
if ($version -ne 'ESP-IDF v5.5.3') { throw "Unexpected version $version" }
$version


[CmdletBinding()]
param(
    [string]$ProjectRoot = "G:\WebRadio_OS_Master",
    [string]$Version = "",
    [switch]$Build,
    [switch]$IncludeFull
)

$ErrorActionPreference = "Stop"
Set-Location $ProjectRoot
[System.Environment]::CurrentDirectory = $ProjectRoot

# 1. Auto-detect version from src\main.cpp unless passed via -Version
if (-not $Version) {
    $mainPath = Join-Path $ProjectRoot "src\main.cpp"
    if (-not (Test-Path $mainPath)) { throw "Missing $mainPath" }
    $mainTxt = Get-Content -Path $mainPath -Raw
    if ($mainTxt -match '\bVersion\s+(\d+\.\d+)\b') {
        $Version = $Matches[1]
    } else {
        throw "Could not detect version from $mainPath. Pass -Version 6.7 explicitly."
    }
}
$Version = $Version.Trim().TrimStart("v", "V")
$tag = "v$Version"
$releaseDir = Join-Path $ProjectRoot "release_$tag"
New-Item -ItemType Directory -Path $releaseDir -Force | Out-Null

# 2. Optional fresh build
$targets = @(
    @{ Env = "esp32p4_es"; Rev = "rev1" },
    @{ Env = "esp32p4";    Rev = "rev3" }
)

if ($Build) {
    foreach ($t in $targets) {
        Write-Host "`n--- Building $($t.Env) ---" -ForegroundColor Cyan
        pio run -e $t.Env
        if ($LASTEXITCODE -ne 0) { throw "Build failed for $($t.Env)" }
    }
}

# 3. Dump all four OTA binaries with exact names into release_v<ver>
foreach ($t in $targets) {
    $buildDir = Join-Path $ProjectRoot ".pio\build\$($t.Env)"
    $otaSrc   = Join-Path $buildDir "firmware.bin"
    if (-not (Test-Path $otaSrc)) {
        throw "Missing $otaSrc. Run with -Build or compile $($t.Env) first."
    }

    $unversionedName = "firmware_p4_$($t.Rev).bin"
    $versionedName   = "firmware_p4_$($t.Rev)_${tag}.bin"

    Copy-Item -Path $otaSrc -Destination (Join-Path $releaseDir $unversionedName) -Force
    Copy-Item -Path $otaSrc -Destination (Join-Path $releaseDir $versionedName)   -Force
    Write-Host "[OK] $($t.Env) -> $unversionedName & $versionedName" -ForegroundColor Green

    # 4. Also dump full flash binary if already generated (or generate with -IncludeFull)
    $factorySrc = Join-Path $buildDir "firmware.factory.bin"
    if (-not (Test-Path $factorySrc)) {
        $mergedAlt = Join-Path $buildDir "firmware.merged.bin"
        if (Test-Path $mergedAlt) { $factorySrc = $mergedAlt }
    }
    if ($IncludeFull -and -not (Test-Path $factorySrc)) {
        Write-Host "  Generating full flash ($($t.Env) -t mergebin)..." -ForegroundColor Yellow
        $prevEap = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        try { pio run -e $t.Env -t mergebin } finally { $ErrorActionPreference = $prevEap }
        if (-not (Test-Path $factorySrc)) {
            $mergedAlt = Join-Path $buildDir "firmware.merged.bin"
            if (Test-Path $mergedAlt) { $factorySrc = $mergedAlt }
        }
    }
    if (Test-Path $factorySrc) {
        $fullName = "firmware_p4_$($t.Rev)_${tag}_full.bin"
        Copy-Item -Path $factorySrc -Destination (Join-Path $releaseDir $fullName) -Force
        Write-Host "[OK] $($t.Env) -> $fullName" -ForegroundColor Cyan
    }
}

Write-Host "`n=== Dumped Release Binaries ($releaseDir) ===" -ForegroundColor Green
Get-ChildItem -Path $releaseDir -Filter "firmware_p4_*.bin" |
    Sort-Object Name |
    Select-Object Name, @{N="SizeMB";E={[math]::Round($_.Length/1MB,2)}}, LastWriteTime |
    Format-Table -AutoSize

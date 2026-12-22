[CmdletBinding()]
param(
    [string]$ProjectRoot = "G:\WebRadio_OS_Master",
    [string[]]$Envs = @("esp32p4_es", "esp32p4"),
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
Set-Location $ProjectRoot
[System.Environment]::CurrentDirectory = $ProjectRoot

$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$lf = [string][char]10
$crlf = [string][char]13 + $lf

# 1. Fetch current system date and time
$now = Get-Date
$dateLong = $now.ToString("dd, MMMM yyyy", [System.Globalization.CultureInfo]::InvariantCulture)   # e.g. 15, December 2026
$dateShort = $now.ToString("dd MMM yyyy", [System.Globalization.CultureInfo]::InvariantCulture)    # e.g. 15 Dec 2026
$dateDot = $now.ToString("dd.MM.yyyy", [System.Globalization.CultureInfo]::InvariantCulture)     # e.g. 15.12.2026
$dateIso = $now.ToString("yyyy-MM-dd", [System.Globalization.CultureInfo]::InvariantCulture)     # e.g. 2026-12-15
$time24 = $now.ToString("HH:mm", [System.Globalization.CultureInfo]::InvariantCulture)            # e.g. 00:31
$dateTimeStamp = "$dateLong $time24"

Write-Host "System Date/Time : $dateTimeStamp ($dateIso)" -ForegroundColor Cyan

# 2. Prompt developer interactively for single-decimal version (e.g., 6.5 or 6.7)
while ($true) {
    $rawVer = Read-Host "Enter target version number (single decimal, e.g. 6.5 or 6.7)"
    $version = $rawVer.Trim().TrimStart("v", "V")
    if ($version -match "^\d+\.\d+$") {
        break
    }
    Write-Warning "Invalid format '$rawVer'. Enter a single-decimal version like 6.5 or 6.7 (second decimal not supported)."
}

$newTag = "v$version"
Write-Host "Target Version   : $version ($newTag)" -ForegroundColor Cyan

# 3. Scan project files for version & date strings to update
$targetDirs = @("src", "lib", "boards") | ForEach-Object { Join-Path $ProjectRoot $_ } | Where-Object { Test-Path $_ }
$extensions = @(".cpp", ".h", ".hpp", ".ino", ".json")

$filesToScan = Get-ChildItem -Path $targetDirs -Recurse -File | Where-Object {
    $extensions -contains $_.Extension.ToLowerInvariant()
}

$updatedFiles = @()

foreach ($file in $filesToScan) {
    $wasReadOnly = $file.IsReadOnly
    if ($wasReadOnly) { $file.IsReadOnly = $false }

    try {
        $orig = [System.IO.File]::ReadAllText($file.FullName, $utf8NoBom)
        $norm = $orig.Replace($crlf, $lf)
        $text = $norm

        if ($file.Name -ne "Audio.cpp") {
            # Update single-decimal firmware version markers (e.g., Version 6.6 -> Version 6.7)
            $text = [regex]::Replace($text, "\bVersion\s+\d+\.\d+\b", "Version $version")
            $text = [regex]::Replace($text, "\bWebRadioOS/\d+\.\d+\b", "WebRadioOS/$version")
            $text = [regex]::Replace($text, "\bWebRadio OS v\d+\.\d+\b", "WebRadio OS $newTag")
            $text = [regex]::Replace($text, ">v\d+\.\d+<", ">$newTag<")
            $text = [regex]::Replace($text, "\bv\d+\.\d+(\s*\()", "$newTag`$1")
            $text = [regex]::Replace($text, '(v4\.assign\(")\d+\.\d+("\))', "`${1}$version`$2")
            $text = [regex]::Replace($text, '(Firmware\s+Ver\s*:\s*)\d+\.\d+', "`${1}$version")
            $text = [regex]::Replace($text, '(s_otaCurrentVer\s*:\s*String\(")\d+\.\d+("\))', "`${1}$version`$2")

            # Update common build date formats when already stamped in the file
            $text = [regex]::Replace($text, "\b\d{1,2},\s+[A-Za-z]+\s+\d{4}\b", $dateLong)
            $text = [regex]::Replace($text, "\b\d{1,2}\s+(?:Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec)\s+\d{4}\b", $dateShort)
            $text = [regex]::Replace($text, "\b\d{2}\.\d{2}\.\d{4}\b", $dateDot)
            $text = [regex]::Replace($text, "\b202\d-\d{2}-\d{2}\b", $dateIso)
        }

        if ($text -ne $norm) {
            $finalText = if ($orig.Contains($crlf)) { $text.Replace($lf, $crlf) } else { $text }
            [System.IO.File]::WriteAllText($file.FullName, $finalText, $utf8NoBom)
            $updatedFiles += $file.FullName.Replace($ProjectRoot + "\", "")
        }
    }
    finally {
        if ($wasReadOnly) {
            (Get-Item $file.FullName).IsReadOnly = $true
        }
    }
}

Write-Host "`n=== Updated Files ===" -ForegroundColor Green
if ($updatedFiles.Count -eq 0) {
    Write-Warning "No matching version/date strings were found to update."
} else {
    $updatedFiles | ForEach-Object { Write-Host "  $_" -ForegroundColor Green }
}

# 4. Run Audio.cpp patch guard before building
$pioPy = Join-Path $env:USERPROFILE ".platformio\penv\Scripts\python.exe"
$guardScript = Join-Path $ProjectRoot "scripts\verify_audio_patches.py"
if ((Test-Path $pioPy) -and (Test-Path $guardScript)) {
    & $pioPy $guardScript
    if ($LASTEXITCODE -ne 0) { throw "Audio patch verification failed." }
}

if ($SkipBuild) {
    Write-Host "`nSkipBuild specified; skipping PlatformIO compile and binary staging." -ForegroundColor Yellow
    exit 0
}

# 5. Build requested environments and stage OTA + Full Flash binaries
$releaseDir = Join-Path $ProjectRoot "release_$newTag"
New-Item -ItemType Directory -Path $releaseDir -Force | Out-Null

foreach ($envName in $Envs) {
    Write-Host "`n--- Building $envName ---" -ForegroundColor Cyan
    pio run -e $envName
    if ($LASTEXITCODE -ne 0) { throw "Build failed for $envName" }

    $builtBin = Join-Path $ProjectRoot ".pio\build\$envName\firmware.bin"
    if (-not (Test-Path $builtBin)) { throw "Missing built binary: $builtBin" }

    $outName = switch ($envName) {
        "esp32p4_es" { "firmware_p4_rev1.bin" }
        "esp32p4"    { "firmware_p4_rev3.bin" }
        default      { "${envName}_${newTag}.bin" }
    }
    Copy-Item -Path $builtBin -Destination (Join-Path $releaseDir $outName) -Force
    Write-Host "  Staged OTA binary : $outName" -ForegroundColor Green

    # Generate full flash image if not already created during build, then stage if available
    $factoryBin = Join-Path $ProjectRoot ".pio\build\$envName\firmware.factory.bin"
    if (-not (Test-Path $factoryBin)) {
        Write-Host "  Attempting full flash build ($envName -t mergebin)..." -ForegroundColor Yellow
        $prevEap = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        try {
            pio run -e $envName -t mergebin
        } finally {
            $ErrorActionPreference = $prevEap
        }
        if (-not (Test-Path $factoryBin)) {
            $mergedAlt = Join-Path $ProjectRoot ".pio\build\$envName\firmware.merged.bin"
            if (Test-Path $mergedAlt) { $factoryBin = $mergedAlt }
        }
    }

    if (Test-Path $factoryBin) {
        $fullOutName = switch ($envName) {
            "esp32p4_es" { "firmware_p4_rev1_${newTag}_full.bin" }
            "esp32p4"    { "firmware_p4_rev3_${newTag}_full.bin" }
            default      { "${envName}_${newTag}_full.bin" }
        }
        Copy-Item -Path $factoryBin -Destination (Join-Path $releaseDir $fullOutName) -Force
        Write-Host "  Staged full flash : $fullOutName" -ForegroundColor Green
    } else {
        Write-Warning "Full flash binary not available for $envName (skipped)."
    }
}

Write-Host "`n=== Staged OTA & Full Flash Binaries ($releaseDir) ===" -ForegroundColor Green
Get-ChildItem -Path $releaseDir | Select-Object Name, Length, LastWriteTime | Format-Table -AutoSize

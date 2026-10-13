# gen_upgrade_config.ps1
# Parse upgrade_ci.h, resolve addresses with rtconfig.h overrides, output JSON.
# No external dependencies - runs on Windows PowerShell 5.1+

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# ============================================================
# 1. Parse rtconfig.h to get SOC_GC9005_* override macros
# ============================================================
$rtconfigPath = Join-Path $scriptDir "..\..\rtconfig.h"
$rtconfigDefines = @{}
if (Test-Path $rtconfigPath) {
    Get-Content $rtconfigPath -Encoding UTF8 | ForEach-Object {
        if ($_ -match '^#define\s+(\w+)\s+(.+)$') {
            $name = $Matches[1]
            $value = $Matches[2] -replace '/\*.*?\*/', '' -replace '//.*$', ''
            $value = $value.Trim()
            if ($value) {
                $rtconfigDefines[$name] = $value
            }
        }
    }
}

# ============================================================
# 2. Resolve all address macros
# ============================================================
$resolved = @{}

# ROM_CONFIG_BASE_ADDR
if ($rtconfigDefines.ContainsKey('SOC_GC9005_ROM_CONFIG_BASE')) {
    $resolved['ROM_CONFIG_BASE_ADDR'] = [Convert]::ToInt64($rtconfigDefines['SOC_GC9005_ROM_CONFIG_BASE'], 16)
} else {
    $resolved['ROM_CONFIG_BASE_ADDR'] = 0xA0070000
}

# CPU0_START_ADDRESS
if ($rtconfigDefines.ContainsKey('SOC_GC9005_CPU0_FLASH_ADDR')) {
    $resolved['CPU0_START_ADDRESS'] = [Convert]::ToInt64($rtconfigDefines['SOC_GC9005_CPU0_FLASH_ADDR'], 16)
} else {
    $resolved['CPU0_START_ADDRESS'] = 0xA0100000
}

# CPU1_START_ADDRESS
if ($rtconfigDefines.ContainsKey('SOC_GC9005_CPU1_FLASH_ADDR')) {
    $resolved['CPU1_START_ADDRESS'] = [Convert]::ToInt64($rtconfigDefines['SOC_GC9005_CPU1_FLASH_ADDR'], 16)
} else {
    $resolved['CPU1_START_ADDRESS'] = 0xA0180000
}

# BOOTLOADER_SAVE_ADDR
if ($rtconfigDefines.ContainsKey('SOC_GC9005_BOOTLOADER_SAVE_ADDR')) {
    $resolved['BOOTLOADER_SAVE_ADDR'] = [Convert]::ToInt64($rtconfigDefines['SOC_GC9005_BOOTLOADER_SAVE_ADDR'], 16)
} else {
    $resolved['BOOTLOADER_SAVE_ADDR'] = $resolved['CPU0_START_ADDRESS'] - 0x80000
}

# TEXTURE_START_ADDRESS
if ($rtconfigDefines.ContainsKey('SOC_GC9005_TEXTURE_FLASH_ADDR')) {
    $resolved['TEXTURE_START_ADDRESS'] = [Convert]::ToInt64($rtconfigDefines['SOC_GC9005_TEXTURE_FLASH_ADDR'], 16)
} elseif ($rtconfigDefines.ContainsKey('SOC_GC9005_DDR_08MB')) {
    $resolved['TEXTURE_START_ADDRESS'] = 0xA0300000
} else {
    $resolved['TEXTURE_START_ADDRESS'] = 0xA0400000
}

# COMMON_BUFFER_ADDRESS
if ($rtconfigDefines.ContainsKey('SOC_GC9005_COMMON_BUFFER_ADDR')) {
    $resolved['COMMON_BUFFER_ADDRESS'] = [Convert]::ToInt64($rtconfigDefines['SOC_GC9005_COMMON_BUFFER_ADDR'], 16)
} else {
    $resolved['COMMON_BUFFER_ADDRESS'] = 0x20180000
}

# Derived macros (based on ROM_CONFIG_BASE_ADDR)
$base = $resolved['ROM_CONFIG_BASE_ADDR']
$resolved['CONFIG_START_ADDRESS']                      = $base + 0x8000
$resolved['UPG_CFG_START_ADDRESS']                     = $base + 0x7000
$resolved['BANK_WRITE_START_ADDR_STORESTRINGTAG_PARA'] = $base + 0xC000
$resolved['BANK_WRITE_START_ADDR_TOUCH_CALI']          = $base + 0xB000
$resolved['BANK_WRITE_START_ADDR_PRODUCT_PARA']        = $base + 0xF000
$resolved['BANK_WRITE_START_ADDR_HWCONFIG']            = $base + 0xE000

Write-Host "=== Resolved Macros ==="
foreach ($k in ($resolved.Keys | Sort-Object)) {
    Write-Host ("  {0,-45} = 0x{1:X8}" -f $k, $resolved[$k])
}

# ============================================================
# 3. Parse upgrade_ci.h and extract UPG_PRECONFIG entries
# ============================================================
$upgradeCiPath = Join-Path $scriptDir "adapt\upgrade_ci.h"
if (-not (Test-Path $upgradeCiPath)) {
    Write-Error "ERROR: upgrade_ci.h not found at $upgradeCiPath"
    exit 1
}

$content = Get-Content $upgradeCiPath -Raw -Encoding UTF8

# Find UPG_PRECONFIG macro body
if ($content -match '(?s)#define\s+UPG_PRECONFIG\s*(.*?)(?=\r?\n\S|/\*{6})') {
    $preconfigBody = $Matches[1]
} else {
    Write-Error "ERROR: UPG_PRECONFIG macro not found in upgrade_ci.h"
    exit 1
}

# Parse each entry: match { ... }
$entryPattern = '\{([^}]+)\}'
$entryMatches = [regex]::Matches($preconfigBody, $entryPattern)

$entries = @()
foreach ($m in $entryMatches) {
    $fieldsStr = $m.Groups[1].Value
    $fields = $fieldsStr -split ',' | ForEach-Object { $_.Trim() }
    if ($fields.Count -lt 15) { continue }

    # pu8UpgFlashStartAdress is the 12th field (index 11)
    $addrField = $fields[11]
    # Strip (uint8_t*) cast and outer parens
    $addrExpr = $addrField -replace '\(\s*uint8_t\s*\*\s*\)', ''
    $addrExpr = $addrExpr.Trim()
    if ($addrExpr -match '^\((.*)\)$') {
        $addrExpr = $Matches[1].Trim()
    }

    # pu8FileName is the last field
    $filenameField = $fields[-1]
    if ($filenameField -match '"([^"]+)"') {
        $filename = $Matches[1]
    } else {
        continue
    }

    $entries += @{ filename = $filename; addrExpr = $addrExpr }
}

# ============================================================
# 4. Resolve each entry's address
# ============================================================
$result = @()
$sortedKeys = $resolved.Keys | Sort-Object { $_.Length } -Descending

foreach ($entry in $entries) {
    # Skip excluded files
    if ($entry.filename -eq 'cpu0_config.bin' -or $entry.filename -eq 'wlanfw.bin') {
        continue
    }

    $expr = $entry.addrExpr
    # Replace macro names with their hex values (longest first)
    foreach ($name in $sortedKeys) {
        if ($expr -match [regex]::Escape($name)) {
            $hexVal = "0x{0:X}" -f $resolved[$name]
            $expr = $expr -replace [regex]::Escape($name), $hexVal
        }
    }

    try {
        $finalAddr = Invoke-Expression $expr
    } catch {
        Write-Host ("WARNING: failed to evaluate '{0}' for {1}: {2}" -f $entry.addrExpr, $entry.filename, $_.Exception.Message)
        $finalAddr = 0
    }

    $result += @{
        file    = $entry.filename
        address = "0x{0:X8}" -f $finalAddr
    }
}

Write-Host ""
Write-Host "=== UPG_PRECONFIG Entries ==="
foreach ($r in $result) {
    Write-Host ("  {0,-25}  addr={1}" -f $r.file, $r.address)
}

# ============================================================
# 5. Write JSON output
# ============================================================
$jsonPath = Join-Path $scriptDir "upgrade_config.json"
$result | ConvertTo-Json -Depth 10 | Set-Content $jsonPath -Encoding UTF8

Write-Host ""
Write-Host (">>> Generated: {0} ({1} entries)" -f $jsonPath, $result.Count)

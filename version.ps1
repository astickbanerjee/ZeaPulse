<#
.SYNOPSIS
    ZeaPulse Version Manager - View, bump, or set the project version.

.EXAMPLE
    .\version.ps1
    .\version.ps1 bump patch
    .\version.ps1 bump minor -Note "Added tray minimize support" -Build
    .\version.ps1 set 3.0.0 -Note "Major UI overhaul"
#>
param(
    [Parameter(Position = 0)]
    [ValidateSet("current", "bump", "set")]
    [string]$Action = "current",

    [Parameter(Position = 1)]
    [string]$Target = "",

    [string]$Note = "",

    [switch]$Build
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$VersionFile = Join-Path $Root "VERSION"
$RcFile      = Join-Path $Root "src\resource.rc"
$GuiFile     = Join-Path $Root "src\network_monitor_gui.c"
$ReleasesMd  = Join-Path $Root "RELEASES.md"

if (-not (Test-Path $VersionFile)) {
    throw "VERSION file not found at $VersionFile"
}

$Current = (Get-Content $VersionFile -Raw).Trim()
if ($Action -eq "current") {
    Write-Host "Current ZeaPulse version: v$Current" -ForegroundColor Cyan
    exit 0
}

if ($Current -notmatch '^(\d+)\.(\d+)\.(\d+)$') {
    throw "Invalid current version format in VERSION: '$Current' (expected X.Y.Z)"
}
$Major = [int]$Matches[1]
$Minor = [int]$Matches[2]
$Patch = [int]$Matches[3]

if ($Action -eq "bump") {
    switch ($Target.ToLower()) {
        "major" { $Major++; $Minor = 0; $Patch = 0 }
        "minor" { $Minor++; $Patch = 0 }
        "patch" { $Patch++ }
        default { throw "Specify bump target: major, minor, or patch" }
    }
    $NewVersion = "$Major.$Minor.$Patch"
}
elseif ($Action -eq "set") {
    if ($Target -notmatch '^(\d+)\.(\d+)\.(\d+)$') {
        throw "Invalid target version '$Target'. Use semantic version format X.Y.Z"
    }
    $Major = [int]$Matches[1]
    $Minor = [int]$Matches[2]
    $Patch = [int]$Matches[3]
    $NewVersion = $Target
}

if ($NewVersion -eq $Current) {
    Write-Host "Version is already v$Current." -ForegroundColor Yellow
    exit 0
}

# 1. Update VERSION
Set-Content -Path $VersionFile -Value $NewVersion -NoNewline
Add-Content -Path $VersionFile -Value ""

# 2. Update src/resource.rc
$RcContent = Get-Content $RcFile -Raw
$RcContent = $RcContent -replace '#define VER_FILEVERSION\s+\d+,\d+,\d+,\d+', "#define VER_FILEVERSION             $Major,$Minor,$Patch,0"
$RcContent = $RcContent -replace '#define VER_FILEVERSION_STR\s+"[^"]+"', "#define VER_FILEVERSION_STR         `"$NewVersion.0\0`""
$RcContent = $RcContent -replace '#define VER_PRODUCTVERSION\s+\d+,\d+,\d+,\d+', "#define VER_PRODUCTVERSION          $Major,$Minor,$Patch,0"
$RcContent = $RcContent -replace '#define VER_PRODUCTVERSION_STR\s+"[^"]+"', "#define VER_PRODUCTVERSION_STR      `"$NewVersion\0`""
Set-Content -Path $RcFile -Value $RcContent -NoNewline

# 3. Update src/network_monitor_gui.c
$GuiContent = Get-Content $GuiFile -Raw
$GuiContent = $GuiContent -replace '#define APP_VERSION\s+"[^"]+"', "#define APP_VERSION     `"$NewVersion`""
Set-Content -Path $GuiFile -Value $GuiContent -NoNewline

# 4. Update RELEASES.md
if (Test-Path $ReleasesMd) {
    $RelContent = Get-Content $ReleasesMd -Raw
    $RelContent = $RelContent -replace ' `Latest`', ''
    $DateStr = Get-Date -Format "yyyy-MM-dd"
    $NoteLine = if ($Note) { "- $Note" } else { "- Maintenance release." }
    $NewEntry = @"
## v$NewVersion ``Latest`` — $DateStr

$NoteLine

---

"@
    $Marker = "<!-- RELEASES_START -->"
    if ($RelContent.Contains($Marker)) {
        $RelContent = $RelContent.Replace($Marker, "$Marker`r`n`r`n$NewEntry")
        Set-Content -Path $ReleasesMd -Value $RelContent -NoNewline
    }
}

Write-Host "Updated ZeaPulse: v$Current -> v$NewVersion" -ForegroundColor Green

if ($Build) {
    & (Join-Path $Root "build.bat")
}

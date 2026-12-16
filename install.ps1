# Virtual Laptop Charger - terminal installer
# Reads version.json from the repo, downloads the latest installer, verifies its
# SHA-256, and runs it. Developed by Dr Ahmad Adel.
#
# Run from PowerShell:
#   irm https://raw.githubusercontent.com/ahmadadelz1/fake-charger/main/install.ps1 | iex
#
[CmdletBinding()]
param(
    [switch]$NoRun,     # download + verify only, do not launch the installer
    [switch]$Silent     # run the installer silently (/S)
)

$ErrorActionPreference = 'Stop'
$ProgressPreference     = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Base = 'https://raw.githubusercontent.com/ahmadadelz1/fake-charger/main'

function Info($m){ Write-Host "==> $m" -ForegroundColor Cyan }
function Ok($m){   Write-Host "    $m" -ForegroundColor Green }
function Die($m){  Write-Host "!!  $m" -ForegroundColor Red; exit 1 }

Info 'Virtual Laptop Charger - terminal installer'

# 1. read the manifest
try   { $meta = Invoke-RestMethod -Uri "$Base/version.json" -UseBasicParsing }
catch { Die "Could not read version.json: $($_.Exception.Message)" }

$ver = $meta.version
$url = $meta.url
$sha = ($meta.sha256).Trim().ToLower()
if (-not $url -or -not $sha) { Die 'version.json is missing url or sha256.' }
Ok "Latest version: $ver"

# 2. download to a temp file
$tmp = Join-Path $env:TEMP ("VirtualLaptopChargerSetup-v{0}.exe" -f $ver)
Info "Downloading installer..."
try   { Invoke-WebRequest -Uri $url -OutFile $tmp -UseBasicParsing }
catch { Die "Download failed: $($_.Exception.Message)" }
$size = [math]::Round((Get-Item $tmp).Length/1MB,2)
Ok "Downloaded $size MB to $tmp"

# 3. verify SHA-256
Info 'Verifying SHA-256...'
$got = (Get-FileHash -Algorithm SHA256 -Path $tmp).Hash.ToLower()
if ($got -ne $sha) {
    Remove-Item $tmp -Force -ErrorAction SilentlyContinue
    Die "Checksum mismatch - file deleted. expected $sha got $got"
}
Ok 'Checksum verified.'

# 4. run (unless -NoRun)
if ($NoRun) { Ok "Saved installer: $tmp (not launched)"; return }
Info 'Launching installer...'
if ($Silent) { Start-Process -FilePath $tmp -ArgumentList '/S' -Wait }
else         { Start-Process -FilePath $tmp -Wait }
Ok 'Done.'

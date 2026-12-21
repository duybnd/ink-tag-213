#!/usr/bin/env pwsh
# ==============================================================================
# build-standalone.ps1
#
# Builds the InkTag WebUI standalone (single-file) web distribution from the
# webui/ source tree, mirroring the steps in .github/workflows/pages.yml.
#
# Output (standalone contract, no Node.js needed at runtime):
#   <outDir>/index.html          - single-file standalone HTML (was InkTag-WebUI.html)
#   <outDir>/assets/             - optional runtime assets (fonts, creation fonts)
#   <outDir>/manual/             - offline manual pages
#   <outDir>/licenses/           - license and third-party notices
#   <outDir>/updates/            - release update metadata
#   <outDir>/LICENSE.txt         - InkTag AGPL v3 notice
#   <outDir>/README.txt          - how to use the standalone bundle
#   <outDir>/THIRD_PARTY_NOTICES.txt - third-party component notices
#
# Prerequisites: Node.js (LTS) and npm must be on PATH.
#
# Usage:
#   pwsh build-standalone.ps1
#   pwsh build-standalone.ps1 -RepoRoot "C:\path\to\repo" -OutDir "C:\path\to\html"
# ==============================================================================

[CmdletBinding()]
param(
    # Root of the ink-tag repository. Defaults to the directory containing this script.
    [string]$RepoRoot,

    # Output directory for the standalone web bundle. Defaults to <RepoRoot>/html.
    [string]$OutDir,

    # If set, skips npm ci (useful when node_modules is already present).
    [switch]$SkipNpmCi,

    # If set, skips the build verification step.
    [switch]$SkipVerify,

    # If set, cleans the output directory before copying.
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'
$PSDefaultParameterValues['*:ErrorAction'] = 'Stop'

# ---------------------------------------------------------------------------
# Resolve paths
# ---------------------------------------------------------------------------
if (-not $RepoRoot) {
    $RepoRoot = Resolve-Path (Split-Path -Parent $PSCommandPath) -ErrorAction SilentlyContinue
    if (-not $RepoRoot) { $RepoRoot = Get-Location }
}
$RepoRoot = Resolve-Path $RepoRoot

if (-not $OutDir) {
    $OutDir = Join-Path $RepoRoot 'html'
}
$OutDir = Resolve-Path $OutDir -ErrorAction SilentlyContinue
if (-not $OutDir) {
    $OutDir = (Join-Path $RepoRoot 'html')
}

$WebUiDir = Join-Path $RepoRoot 'webui'
$DistDir  = Join-Path $WebUiDir 'dist'
$StandaloneDir = Join-Path $DistDir 'standalone'

# ---------------------------------------------------------------------------
# Helper: require a command on PATH
# ---------------------------------------------------------------------------
function Require-Command {
    param([string]$Name, [string]$InstallHint)
    if (-not (Get-Command $Name -ErrorAction SilentlyContinue)) {
        Write-Error "Required command '$Name' not found on PATH. $InstallHint"
    }
}

Require-Command -Name 'node' -InstallHint 'Install Node.js (LTS) from https://nodejs.org/ and ensure npm is on PATH.'
Require-Command -Name 'npm'  -InstallHint 'Install Node.js (LTS) from https://nodejs.org/ and ensure npm is on PATH.'

if (-not (Test-Path $WebUiDir)) {
    Write-Error "WebUI source directory not found: $WebUiDir"
}

# ---------------------------------------------------------------------------
# Step 0: report environment
# ---------------------------------------------------------------------------
Write-Host "=== InkTag WebUI standalone builder ===" -ForegroundColor Cyan
Write-Host "Repo root : $RepoRoot"
Write-Host "WebUI src : $WebUiDir"
Write-Host "Output dir: $OutDir"
Write-Host "Node      : $(node --version)"
Write-Host "NPM       : $(npm --version)"
Write-Host ""

# ---------------------------------------------------------------------------
# Step 1: install dependencies (npm ci)
# ---------------------------------------------------------------------------
if (-not $SkipNpmCi) {
    $lockFile = Join-Path $WebUiDir 'package-lock.json'
    if (-not (Test-Path $lockFile)) {
        Write-Error "package-lock.json not found in $WebUiDir. Run 'npm install' first or check the checkout."
    }

    Write-Host "[1/5] Installing WebUI dependencies (npm ci) ..." -ForegroundColor Yellow
    npm ci --no-audit --no-fund
    $LastExitCode = $LASTEXITCODE
    if ($LastExitCode -ne 0) {
        Write-Error "npm ci failed with exit code $LastExitCode"
    }
    Write-Host "    dependencies installed." -ForegroundColor Green
} else {
    Write-Host "[1/5] Skipping npm ci (-SkipNpmCi)." -ForegroundColor Gray
}

# ---------------------------------------------------------------------------
# Step 2: build WebUI from source
# ---------------------------------------------------------------------------
# npm run build = tsc -b && vite build --mode static && vite build --mode standalone
#               && node tools/finalize-standalone.mjs && node tools/verify-builds.mjs
# This produces:
#   dist/static/          (external-asset build, deployed to GitHub Pages)
#   dist/standalone/      (single-file build, InkTag-WebUI.html + assets/)
Write-Host "[2/5] Building WebUI from source (npm run build) ..." -ForegroundColor Yellow
npm run build
$LastExitCode = $LASTEXITCODE
if ($LastExitCode -ne 0) {
    Write-Error "npm run build failed with exit code $LastExitCode"
}
Write-Host "    build completed." -ForegroundColor Green

# ---------------------------------------------------------------------------
# Step 3: verify the standalone contract
# ---------------------------------------------------------------------------
$standaloneHtml = Join-Path $StandaloneDir 'InkTag-WebUI.html'
if (-not (Test-Path $standaloneHtml)) {
    Write-Error "Expected standalone output not found: $standaloneHtml"
}
$standaloneAssets = Join-Path $StandaloneDir 'assets'
if (-not (Test-Path $standaloneAssets)) {
    Write-Warning "Standalone assets folder not found (may be empty build): $standaloneAssets"
}

if (-not $SkipVerify) {
    Write-Host "[3/5] Verifying standalone build (node tools/verify-builds.mjs) ..." -ForegroundColor Yellow
    node Join-Path $WebUiDir 'tools' 'verify-builds.mjs'
    $LastExitCode = $LASTEXITCODE
    if ($LastExitCode -ne 0) {
        Write-Error "verify-builds.mjs failed with exit code $LastExitCode"
    }
    Write-Host "    verification passed." -ForegroundColor Green
} else {
    Write-Host "[3/5] Skipping verification (-SkipVerify)." -ForegroundColor Gray
}

# ---------------------------------------------------------------------------
# Step 4: prepare output directory
# ---------------------------------------------------------------------------
if ($Clean -and (Test-Path $OutDir)) {
    Write-Host "[4/5] Cleaning output directory: $OutDir" -ForegroundColor Yellow
    Remove-Item -Recurse -Force $OutDir
}

if (-not (Test-Path $OutDir)) {
    New-Item -ItemType Directory -Path $OutDir | Out-Null
}

# ---------------------------------------------------------------------------
# Step 5: copy standalone artifacts into output directory
# ---------------------------------------------------------------------------
Write-Host "[5/5] Publishing standalone bundle to: $OutDir" -ForegroundColor Yellow

# --- The single-file HTML: InkTag-WebUI.html -> index.html ---
Copy-Item -Path $standaloneHtml -Destination (Join-Path $OutDir 'index.html') -Force

# --- assets/ (optional runtime assets, copied verbatim) ---
if (Test-Path $standaloneAssets) {
    Copy-Item -Path $standaloneAssets -Destination (Join-Path $OutDir 'assets') -Recurse -Force
}

# --- manual/ ---
$srcManual = Join-Path $WebUiDir 'manual'
$dstManual = Join-Path $OutDir 'manual'
if (Test-Path $srcManual) {
    Copy-Item -Path $srcManual -Destination $dstManual -Recurse -Force
}

# --- updates/ ---
$srcUpdates = Join-Path $WebUiDir 'updates'
$dstUpdates = Join-Path $OutDir 'updates'
if (Test-Path $srcUpdates) {
    Copy-Item -Path $srcUpdates -Destination $dstUpdates -Recurse -Force
}

# --- licenses/ ---
$srcLicenses = Join-Path $WebUiDir 'licenses'
$dstLicenses = Join-Path $OutDir 'licenses'
if (Test-Path $srcLicenses) {
    Copy-Item -Path $srcLicenses -Destination $dstLicenses -Recurse -Force
}

# --- LICENSING.txt + THIRD_PARTY_NOTICES.txt into licenses/ ---
$srcLicensing = Join-Path $DistDir 'static' 'LICENSING.txt'
$srcThirdParty = Join-Path $DistDir 'static' 'THIRD_PARTY_NOTICES.txt'
if (Test-Path $srcLicensing) {
    Copy-Item -Path $srcLicensing -Destination (Join-Path $dstLicenses 'LICENSING.txt') -Force
}
if (Test-Path $srcThirdParty) {
    Copy-Item -Path $srcThirdParty -Destination (Join-Path $dstLicenses 'THIRD_PARTY_NOTICES.txt') -Force
}

# --- Top-level repo docs for the standalone bundle ---
# The AGPL license and WebUI README live in webui/; copy them into the bundle.
$webuiLicense = Join-Path $WebUiDir 'LICENSE'
$webuiReadme  = Join-Path $WebUiDir 'README.md'
$dstLicense   = Join-Path $OutDir 'LICENSE.txt'
$dstReadme    = Join-Path $OutDir 'README.txt'
if (Test-Path $webuiLicense) { Copy-Item -Path $webuiLicense -Destination $dstLicense -Force }
if (Test-Path $webuiReadme)  { Copy-Item -Path $webuiReadme  -Destination $dstReadme -Force }

# --- Top-level THIRD_PARTY_NOTICES.txt (if present at repo root) ---
$repoThirdParty = Join-Path $RepoRoot 'THIRD_PARTY_NOTICES.txt'
$webuiThirdParty = Join-Path $WebUiDir 'THIRD_PARTY_NOTICES.txt'
if (Test-Path $repoThirdParty) {
    Copy-Item -Path $repoThirdParty -Destination (Join-Path $OutDir 'THIRD_PARTY_NOTICES.txt') -Force
} elseif (Test-Path $webuiThirdParty) {
    Copy-Item -Path $webuiThirdParty -Destination (Join-Path $OutDir 'THIRD_PARTY_NOTICES.txt') -Force
}

# ---------------------------------------------------------------------------
# Done
# ---------------------------------------------------------------------------
Write-Host ""
Write-Host "=== Standalone build complete ===" -ForegroundColor Cyan
Write-Host "Open: $OutDir/index.html"
Write-Host "Keep 'assets/' beside index.html. No Node.js is required at runtime."
Write-Host ""

return 0
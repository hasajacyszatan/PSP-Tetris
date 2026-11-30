# Builds Debug in WSL into build/, makes sure PPSSPP sees that folder live,
# and starts the emulator. Usage: .\build-debug.ps1
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$drive = $root.Substring(0, 1).ToLowerInvariant()
$rest = $root.Substring(2).Replace('\', '/')
$wslRoot = "/mnt/$drive$rest"

Write-Host "== Building Debug (WSL) =="
& wsl -d Ubuntu -- bash "$wslRoot/build-debug-wsl.sh"
if ($LASTEXITCODE -ne 0) { throw "Build failed (code $LASTEXITCODE)" }

$buildDir = Join-Path $root 'build'
$memstick = Join-Path $env:USERPROFILE 'Documents\PPSSPP\PSP\GAME\PSPTetris'
New-Item -ItemType Directory -Force -Path $memstick | Out-Null

# Jeśli PSP\GAME\PSPTetris jest junctionem do build/, pliki są już na miejscu.
# Kopiowanie source==destination kończy się błędem "Cannot overwrite ... with itself".
$isLiveLink = $false
$linkItem = Get-Item -LiteralPath $memstick -Force -ErrorAction SilentlyContinue
if ($linkItem -and $linkItem.LinkType -eq 'Junction') {
    $target = [string]($linkItem.Target | Select-Object -First 1)
    if ($target -and (Test-Path -LiteralPath $target)) {
        $isLiveLink = ((Resolve-Path -LiteralPath $target).Path -ieq $buildDir)
    }
}

if ($isLiveLink) {
    Write-Host "== $memstick is a junction to $buildDir - no copy needed =="
} else {
    $patterns = @('*.png', '*.jpg', '*.ttf', '*.ogg', 'EBOOT.PBP', 'PSPTetris.elf')
    Write-Host "== Copying to $memstick =="
    foreach ($pattern in $patterns) {
        Get-ChildItem -Path $buildDir -Filter $pattern -File -ErrorAction SilentlyContinue |
            ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $memstick -Force }
    }
}

if (-not (Test-Path (Join-Path $memstick 'EBOOT.PBP'))) { throw 'Missing EBOOT.PBP after deploy' }
if (-not (Test-Path (Join-Path $memstick 'PSPTetris.elf'))) { throw 'Missing PSPTetris.elf (symbols for PPSSPP)' }

$ppsspp = 'C:\Program Files\PPSSPP\PPSSPPWindows64.exe'
if (Test-Path $ppsspp) {
    Write-Host "== Starting PPSSPP =="
    Start-Process -FilePath $ppsspp -ArgumentList ('"{0}"' -f $memstick)
} else {
    Write-Warning "PPSSPP not found at $ppsspp - start it manually and pick the game from Homebrew."
}

Write-Host ""
Write-Host "Done. Debugger should open when the game starts."
Write-Host "Remote debugger: http://localhost:56244/debugger/index.html"

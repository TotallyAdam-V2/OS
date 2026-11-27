param(
    [string]$Boot0,
    [string]$Stage2,
    [string]$FileSystem,
    [string]$Output,
    [int]$FSLba = 160,
    [int]$Stage2Sectors = 16
)

$ErrorActionPreference = 'Stop'

$boot = [IO.File]::ReadAllBytes($Boot0)
$stage = [IO.File]::ReadAllBytes($Stage2)
$fs = [IO.File]::ReadAllBytes($FileSystem)

if ($boot.Length -ne 512) { throw "boot sector must be 512 bytes, got $($boot.Length)" }
if ($stage.Length -gt $Stage2Sectors * 512) {
    throw "stage 2 is $($stage.Length) bytes, limit is $($Stage2Sectors * 512)"
}

$img = New-Object byte[] ($FSLba * 512 + $fs.Length)
[Array]::Copy($boot, 0, $img, 0, 512)
[Array]::Copy($stage, 0, $img, 512, $stage.Length)
[Array]::Copy($fs, 0, $img, $FSLba * 512, $fs.Length)
[IO.File]::WriteAllBytes($Output, $img)

Write-Host "OS image: $Output ($($img.Length) bytes; stage 2 $($stage.Length) bytes)"

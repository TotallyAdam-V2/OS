param(
    [Parameter(Mandatory=$true)][string]$Root,
    [Parameter(Mandatory=$true)][string]$Output,
    [int]$FSLba = 64
)

$ErrorActionPreference = 'Stop'

$bps          = 512
$spc          = 1
$reserved     = 4
$fatCount     = 2
$fatSectors   = 8
$totalSectors = 1024
$rootCluster  = 2
$dataSector   = $reserved + $fatCount * $fatSectors
$fatEntries   = $fatSectors * $bps / 4

function W16([byte[]]$b, [int]$o, [int]$v) {
    $b[$o]     = [byte]($v -band 0xFF)
    $b[$o + 1] = [byte](($v -shr 8) -band 0xFF)
}
function W32([byte[]]$b, [int]$o, [long]$v) {
    $b[$o]     = [byte]($v -band 0xFF)
    $b[$o + 1] = [byte](($v -shr 8)  -band 0xFF)
    $b[$o + 2] = [byte](($v -shr 16) -band 0xFF)
    $b[$o + 3] = [byte](($v -shr 24) -band 0xFF)
}
function Copy-In([byte[]]$dst, [int]$off, [byte[]]$src) {
    [Array]::Copy($src, 0, $dst, $off, $src.Length)
}
function Name83([string]$name) {
    if ($name -eq '.')  { return '.          ' }
    if ($name -eq '..') { return '..         ' }
    $parts = $name.Split('.')
    $base = $parts[0].ToUpperInvariant().PadRight(8, ' ').Substring(0, 8)
    $ext  = '   '
    if ($parts.Length -gt 1) {
        $ext = $parts[1].ToUpperInvariant().PadRight(3, ' ').Substring(0, 3)
    }
    return $base + $ext
}
function New-DirEntry([string]$name83, [int]$attr, [int]$cluster, [long]$size) {
    $e = New-Object byte[] 32
    Copy-In $e 0 ([Text.Encoding]::ASCII.GetBytes($name83))
    $e[11] = [byte]$attr
    W16 $e 20 ($cluster -shr 16)
    W16 $e 26 ($cluster -band 0xFFFF)
    W32 $e 28 $size
    return $e
}

$nodes = @(
    @{ path='/';                 kind='dir';  name='';          src=$null; cluster=2;  parent=2 }
    @{ path='/BIN';              kind='dir';  name='BIN';       src=$null; cluster=3;  parent=2 }
    @{ path='/USER';             kind='dir';  name='USER';      src=$null; cluster=4;  parent=2 }
    @{ path='/BIN/DRIVERS';      kind='dir';  name='DRIVERS';   src=$null; cluster=5;  parent=3 }
    @{ path='/BIN/CONSOLE.ELF';  kind='file'; name='CONSOLE.ELF'; src='BIN\CONSOLE.ELF'; cluster=6;  parent=3 }
    @{ path='/BIN/HELLO.ELF';    kind='file'; name='HELLO.ELF';   src='BIN\HELLO.ELF';   cluster=7;  parent=3 }
    @{ path='/BIN/RUN.BIN';      kind='file'; name='RUN.BIN';     src='BIN\RUN.BIN';     cluster=8;  parent=3 }
    @{ path='/BIN/DRIVERS/KBD.ELF';    kind='file'; name='KBD.ELF';    src='BIN\DRIVERS\KBD.ELF';    cluster=9;  parent=5 }
    @{ path='/BIN/DRIVERS/VIDEO.ELF';  kind='file'; name='VIDEO.ELF';  src='BIN\DRIVERS\VIDEO.ELF';  cluster=10; parent=5 }
    @{ path='/BIN/DRIVERS/TIMER.BIN';  kind='file'; name='TIMER.BIN';  src='BIN\DRIVERS\TIMER.BIN';  cluster=11; parent=5 }
    @{ path='/BIN/DRIVERS/NET.BIN';    kind='file'; name='NET.BIN';    src='BIN\DRIVERS\NET.BIN';    cluster=12; parent=5 }
    @{ path='/USER/README.TXT';  kind='file'; name='README.TXT'; src='USER\README.TXT'; cluster=13; parent=4 }
    @{ path='/KERNEL.ELF';       kind='file'; name='KERNEL.ELF'; src='KERNEL.ELF';      cluster=14; parent=2 }
)

$nextFree = 32
foreach ($n in $nodes) {
    if ($n.kind -ne 'file') { $n.clusters = @($n.cluster); continue }
    $src = Join-Path $Root ($n.src -replace '\\', [IO.Path]::DirectorySeparatorChar)
    if (-not (Test-Path $src)) { throw "missing payload: $src" }
    $data = [IO.File]::ReadAllBytes($src)
    $n.data = $data
    $need = [Math]::Max(1, [Math]::Ceiling($data.Length / $bps))
    $chain = @($n.cluster)
    for ($i = 1; $i -lt $need; $i++) {
        $chain += $nextFree
        $nextFree++
    }
    $n.clusters = $chain
}
if ($nextFree -ge $fatEntries) { throw "FAT too small" }

$fat = New-Object 'int[]' $fatEntries
$fat[0] = 0x0FFFFFF8
$fat[1] = 0x0FFFFFFF
foreach ($n in $nodes) {
    $c = $n.clusters
    for ($i = 0; $i -lt $c.Count; $i++) {
        $fat[$c[$i]] = if ($i -lt $c.Count - 1) { $c[$i + 1] } else { 0x0FFFFFFF }
    }
}
$fatBytes = New-Object byte[] ($fatSectors * $bps)
for ($i = 0; $i -lt $fatEntries; $i++) { W32 $fatBytes ($i * 4) $fat[$i] }

$boot = New-Object byte[] 512
$boot[0] = 0xEB; $boot[1] = 0x58; $boot[2] = 0x90
Copy-In $boot 3 ([Text.Encoding]::ASCII.GetBytes('OS      '))
W16 $boot 11 $bps
$boot[13] = [byte]$spc
W16 $boot 14 $reserved
$boot[16] = [byte]$fatCount
W16 $boot 17 0
W16 $boot 19 0
$boot[21] = 0xF8
W16 $boot 22 0
W16 $boot 24 63
W16 $boot 26 255
W32 $boot 28 $FSLba
W32 $boot 32 $totalSectors
W32 $boot 36 $fatSectors
W16 $boot 40 0
W32 $boot 44 $rootCluster
W16 $boot 48 1
W16 $boot 50 6
$boot[52] = 0x29
W32 $boot 53 0x12345678
Copy-In $boot 57 ([Text.Encoding]::ASCII.GetBytes('OS          '))
Copy-In $boot 66 ([Text.Encoding]::ASCII.GetBytes('FAT32   '))
$boot[510] = 0x55; $boot[511] = 0xAA

$fsinfo = New-Object byte[] 512
W32 $fsinfo 0   0x41615252
W32 $fsinfo 0x1E0 0x61417272
W32 $fsinfo 0x1E4 0xFFFFFFFF
W32 $fsinfo 0x1E8 $rootCluster
$fsinfo[510] = 0x55; $fsinfo[511] = 0xAA

$clusters = @{}
foreach ($n in $nodes) {
    $payload = New-Object byte[] ($bps * $n.clusters.Count)

    if ($n.kind -eq 'dir') {
        $me = New-DirEntry (Name83 '.') 0x10 $n.cluster 0
        $parent = if ($n.path -eq '/') { $n.cluster } else { $n.parent }
        $parentName = if ($n.path -eq '/') { '.' } else { '..' }
        $parentEntry = New-DirEntry (Name83 $parentName) 0x10 $parent 0
        Copy-In $payload 0   $me
        Copy-In $payload 32  $parentEntry

        $slot = 2
        foreach ($child in $nodes) {
            if ($child.parent -ne $n.cluster -or $child.path -eq '/') { continue }
            $attr = if ($child.kind -eq 'dir') { 0x10 } else { 0x20 }
            $size = if ($child.kind -eq 'dir') { 0 } else { $child.data.Length }
            $e = New-DirEntry (Name83 $child.name) $attr $child.cluster $size
            Copy-In $payload ($slot * 32) $e
            $slot++
        }
    } else {
        for ($i = 0; $i -lt $n.clusters.Count; $i++) {
            $c = $n.clusters[$i]
            $part = New-Object byte[] $bps
            $start = $i * $bps
            $len = [Math]::Min($bps, $n.data.Length - $start)
            if ($len -gt 0) { [Array]::Copy($n.data, $start, $part, 0, $len) }
            $clusters[$c] = $part
        }
    }
    if ($n.kind -eq 'dir') { $clusters[$n.cluster] = $payload }
}

$img = New-Object byte[] ($totalSectors * $bps)
Copy-In $img 0 $boot
Copy-In $img ($bps * 1) $fsinfo
Copy-In $img ($bps * 6) $boot
Copy-In $img ($bps * $reserved) $fatBytes
Copy-In $img ($bps * ($reserved + $fatSectors)) $fatBytes
foreach ($key in $clusters.Keys) {
    $cluster = [int]$key
    $sector = $dataSector + ($cluster - 2) * $spc
    Copy-In $img ($sector * $bps) $clusters[$key]
}

[IO.File]::WriteAllBytes($Output, $img)
Write-Host "FAT32 image: $Output ($($img.Length) bytes, $totalSectors sectors, clusters 2..$($nextFree-1))"

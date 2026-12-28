# Funções usadas por instalar, remover e restaurar. Só leem e copiam arquivos do mod; nenhum arquivo do jogo é alterado.
$ErrorActionPreference = 'Stop'
$Versao  = '1.0.0-RC1'
$ExeHash = '769DE6179D1D564E1980CDCA0DE47C3472D335BBCCA106937EC0A51D83601CD8'   # MK10.exe da Steam, build 5780873
$DllHash = 'BADC560E509EB3DC416B9C0AA9D17541AB297FB38D2FDFAE52D9699D8C8AED1B'   # Ultimate ASI Loader x64 v10.1.4
$DoMod   = 'MKXTag.asi', 'MKXTag.ini', 'MKXTag_duplas.ini', 'MKXTag.log', 'MKXTag_desempenho.csv'
$Pt      = (Get-UICulture).TwoLetterISOLanguageName -eq 'pt'

function T($p, $e) { if ($Pt) { $p } else { $e } }
function Say($p, $e, $cor = 'Gray') { Write-Host (T $p $e) -ForegroundColor $cor }
function Fail($p, $e) { throw (T $p $e) }
function Get-Sha($p) { (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash }

function Get-SteamPath {
  foreach ($k in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam') {
    $r = Get-ItemProperty $k -ErrorAction SilentlyContinue
    foreach ($p in $r.SteamPath, $r.InstallPath) { if ($p -and (Test-Path -LiteralPath $p)) { return ($p -replace '/', '\') } }
  }
  'C:\Program Files (x86)\Steam'
}
# Procura o jogo em todas as bibliotecas da Steam. Só leitura.
function Find-Game($steam) {
  $libs = @($steam); $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
  if (Test-Path -LiteralPath $vdf) {
    $libs += [regex]::Matches((Get-Content -LiteralPath $vdf -Raw), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' }
  }
  foreach ($l in ($libs | Select-Object -Unique)) {
    $dir = 'MK10'; $acf = "$l\steamapps\appmanifest_307780.acf"
    if ((Test-Path -LiteralPath $acf) -and (Get-Content -LiteralPath $acf -Raw) -match '"installdir"\s+"([^"]+)"') { $dir = $Matches[1] }
    $p = "$l\steamapps\common\$dir\Binaries\Retail"
    if (Test-Path -LiteralPath "$p\MK10.exe") { return $p }
  }
}
function Resolve-Game($pasta, $steam) {
  if (-not $pasta) { $pasta = Find-Game $steam }
  if (-not $pasta) { Fail 'Mortal Kombat XL não encontrado nas bibliotecas da Steam. Use: -Pasta "D:\...\MK10\Binaries\Retail"' 'Mortal Kombat XL was not found in your Steam libraries. Use: -Pasta "D:\...\MK10\Binaries\Retail"' }
  if (-not (Test-Path -LiteralPath (Join-Path $pasta 'MK10.exe'))) { Fail "MK10.exe não está em $pasta" "MK10.exe is not in $pasta" }
  (Resolve-Path -LiteralPath $pasta).ProviderPath
}
function Assert-Closed {
  if (Get-Process MK10, MK10Game, MKXLauncher -ErrorAction SilentlyContinue) { Fail 'o jogo está aberto. Feche-o e tente de novo.' 'the game is running. Close it and try again.' }
}
# Falha antes de mudar qualquer coisa se a pasta ou um arquivo do mod não puder ser gravado.
function Assert-Writable($pasta) {
  $t = Join-Path $pasta 'MKXTag_teste.tmp'; [IO.File]::WriteAllText($t, ''); Remove-Item -LiteralPath $t
  foreach ($n in $DoMod + 'dinput8.dll') {
    $f = Join-Path $pasta $n
    if (Test-Path -LiteralPath $f) { try { [IO.File]::Open($f, 'Open', 'ReadWrite', 'None').Close() } catch { Fail "$n está em uso ou protegido contra gravação. Nada foi alterado." "$n is in use or write-protected. Nothing was changed." } }
  }
}
function Get-Loader($pasta) {                                        # nenhum | nosso | outro
  $d = Join-Path $pasta 'dinput8.dll'
  if (-not (Test-Path -LiteralPath $d)) { 'nenhum' } elseif ((Get-Sha $d) -eq $DllHash) { 'nosso' } else { 'outro' }
}
function Get-OtherMods($pasta) {
  $o = @(Get-ChildItem -LiteralPath $pasta -File -Filter *.asi | Where-Object Name -ne 'MKXTag.asi')
  foreach ($d in 'scripts', 'plugins', 'update') { $q = Join-Path $pasta $d; if (Test-Path -LiteralPath $q) { $o += Get-ChildItem -LiteralPath $q -File -Filter *.asi } }
  @($o)
}
function Get-Proxies($pasta) {                                       # DLLs que outros mods usam para entrar no jogo; o original não traz nenhuma
  @('dxgi.dll', 'd3d11.dll', 'dsound.dll', 'version.dll', 'winmm.dll', 'wininet.dll', 'winhttp.dll', 'xinput1_3.dll', 'xinput9_1_0.dll' | Where-Object { Test-Path -LiteralPath (Join-Path $pasta $_) })
}
# Guarda os arquivos do mod que estão na pasta do jogo. Devolve a pasta da cópia, ou nada se não havia mod.
function Backup-Mod($pasta, $dados) {
  $ha = @($DoMod | Where-Object { Test-Path -LiteralPath (Join-Path $pasta $_) }); if (-not $ha) { return }
  $para = Join-Path $dados ('versoes\' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss-fff')); New-Item -ItemType Directory -Force $para | Out-Null
  foreach ($n in $ha) { Copy-Item -LiteralPath (Join-Path $pasta $n) -Destination $para }
  if ((Get-Loader $pasta) -eq 'nosso') { Copy-Item -LiteralPath (Join-Path $pasta 'dinput8.dll') -Destination $para }
  foreach ($f in Get-ChildItem -LiteralPath $para -File) { if ((Get-Sha $f.FullName) -ne (Get-Sha (Join-Path $pasta $f.Name))) { Fail "a cópia de $($f.Name) não confere. Nada foi alterado." "the backup of $($f.Name) does not match. Nothing was changed." } }
  $para
}
# Apaga da pasta do jogo só o que é do MKXTag. O carregador fica se outro mod precisar dele.
function Remove-Mod($pasta) {
  if ((Get-Loader $pasta) -eq 'nosso' -and -not (Get-OtherMods $pasta)) { Remove-Item -LiteralPath (Join-Path $pasta 'dinput8.dll') }   # primeiro: sem ele o mod não carrega
  foreach ($n in $DoMod) { $f = Join-Path $pasta $n; if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f } }
}
function Restore-Mod($de, $pasta) {
  Remove-Mod $pasta
  $f = @(Get-ChildItem -LiteralPath $de -File | Where-Object { $_.Name -in ($DoMod + 'dinput8.dll') } | Sort-Object { $_.Name -eq 'dinput8.dll' })
  foreach ($x in $f) { if ($x.Name -ne 'dinput8.dll' -or (Get-Loader $pasta) -eq 'nenhum') { Copy-Item -LiteralPath $x.FullName -Destination $pasta } }
}
# INI novo com os valores que o usuário tinha mudado no antigo. Chaves que não existem mais são ignoradas.
function Merge-Ini($antigo, $novo) {
  $sec = ''; $val = @{}; $golpes = @()
  foreach ($l in [IO.File]::ReadAllLines($antigo)) {
    if ($l -match '^\s*\[(.+)\]') { $sec = $Matches[1] }
    elseif ($sec -eq 'MKXTag' -and $l -match '^\s*(\w+)\s*=\s*(.*?)\s*$') { $val[$Matches[1]] = $Matches[2] }
    elseif ($sec -eq 'AssistMoves' -and $l -match '^\s*\w+\s*=') { $golpes += $l }
  }
  $mudou = @(); $sec = ''
  $out = foreach ($l in [IO.File]::ReadAllLines($novo)) {
    if ($l -match '^\s*\[(.+)\]') { $sec = $Matches[1] }
    if ($sec -eq 'MKXTag' -and $l -match '^(\w+)=(.*)$' -and $val.ContainsKey($Matches[1]) -and $val[$Matches[1]] -ne $Matches[2]) { $mudou += $Matches[1]; $Matches[1] + '=' + $val[$Matches[1]] } else { $l }
  }
  [pscustomobject]@{ Linhas = @($out) + $golpes; Mantidas = $mudou + @($golpes | ForEach-Object { ($_ -split '=')[0].Trim() }) }
}

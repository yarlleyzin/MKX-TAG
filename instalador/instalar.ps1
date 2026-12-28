# Instala ou atualiza o MKXTag. Só acrescenta arquivos novos à pasta do MK10.exe; nenhum arquivo do jogo é alterado.
#   -Pasta <pasta do MK10.exe>   -Simular: só confere   -SemBackup: não copia os saves   -PermitirOutrosMods: aceita outros mods (por sua conta)
param([string]$Pasta, [string]$Steam, [string]$Dados, [switch]$Simular, [switch]$SemBackup, [switch]$PermitirOutrosMods)
. "$PSScriptRoot\comum.ps1"
$iniOriginais = @(
  'DDFF134807349594BEDBDE6034BCF4A7131BF2477DBC2B576911B1AE6D429F1D',
  '8CDA8041234AE8F7AC80DCBE6513073841FB19A8A386B3CDB77BB661D9C7D00E',
  '5894096902158E434E1BDDEA53B7D0651F425214EB236F07649EAC8CEB8D08FF',
  '7EA01D7A312ECDD954ADEC2BD48EBFDBEB46CAC773E012B44821B739AB21C36C',
  '69E31AAA693FC640479AE4FF51F8305DAF52E5F310314F689BBCE049FE3B6DDC',
  'A361D22FFE3A92C560CACF3EEBCF6C79BEBF6F4FFCEF7F1BB6FF489FB257435B',
  'E797F8858368B7544A6A5DEF80D27D60C11908632F5D8947D5AB7DEE6F2A0D72',
  '0CCB9F4BCFC273FCC83207D2898CB3A8A1B6557BB8E38BD205B162DA64E2B263',
  '3406C8D8861FB62662F8F9E926A3B07C2CBB14A211A25C23C7101DB200E7E5E2',
  '3F06193AD0C771DF6E953CBBE3C3AA005C3EC2EB7C381985CF04E4AE7436EDF9',
  '9572FF47F34F083B03DE1546914982492BA52A5606A998F21C5F375F83295B12',
  '9705E5C6B24E990A0D28EC8C9DE13630E5214A4E55DCA8FBA4698064B44AD25F',
  '4D8E1E74E71C25F92BF4105F49DB7DD8675329FF8BCCB9B99D444A18FF436D42'
)
$mexeu = $false; $volta = $null
try {
  if (-not $Steam) { $Steam = Get-SteamPath }
  if (-not $Dados) { $Dados = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'MKXTag' }
  Say "MKXTag $Versao - instalador" "MKXTag $Versao - installer" 'White'

  # 1) conferir tudo antes de copiar qualquer coisa
  $Pasta = Resolve-Game $Pasta $Steam; Say "Jogo: $Pasta" "Game: $Pasta"
  Assert-Closed
  if ((Get-Sha "$Pasta\MK10.exe") -ne $ExeHash) { Fail 'esta versão do MK10.exe não é a compatível (Steam, build 5780873). O mod não foi instalado.' 'this MK10.exe is not the supported version (Steam, build 5780873). The mod was not installed.' }
  $lista = @{}
  foreach ($l in Get-Content -LiteralPath "$PSScriptRoot\SHA256SUMS.txt") { if ($l -match '^([0-9A-Fa-f]{64})\s+\*?(.+)$') { $lista[$Matches[2]] = $Matches[1] } }
  foreach ($n in 'MKXTag.asi', 'MKXTag.ini', 'dinput8.dll') {
    if (-not (Test-Path -LiteralPath "$PSScriptRoot\$n")) { Fail "falta $n no pacote. O antivírus pode ter removido; baixe de novo." "$n is missing from the package. Your antivirus may have removed it; download it again." }
    if ((Get-Sha "$PSScriptRoot\$n") -ne $lista[$n]) { Fail "$n do pacote está diferente do original." "$n in the package differs from the original." }
  }
  if ((Get-Sha "$PSScriptRoot\dinput8.dll") -ne $DllHash) { Fail 'dinput8.dll não é o Ultimate ASI Loader esperado.' 'dinput8.dll is not the expected Ultimate ASI Loader.' }

  # 2) conflitos
  $carregador = Get-Loader $Pasta
  if ($carregador -eq 'outro') { Fail 'já existe outro dinput8.dll na pasta do jogo (outro mod). Nada foi sobrescrito.' 'another dinput8.dll already exists in the game folder (another mod). Nothing was overwritten.' }
  $outros = @(Get-OtherMods $Pasta | ForEach-Object Name) + @(Get-Proxies $Pasta)
  if ($outros) {
    $nomes = $outros -join ', '
    if ($outros -match 'MKXHook') { Fail "MKXHook encontrado ($nomes). Ele altera o mesmo ponto do jogo e não pode ser usado junto." "MKXHook found ($nomes). It changes the same spot of the game and cannot be used together." }
    if (-not $PermitirOutrosMods) { Fail "outros mods na pasta do jogo: $nomes. Remova-os ou use -PermitirOutrosMods por sua conta." "other mods in the game folder: $nomes. Remove them or use -PermitirOutrosMods at your own risk." }
    Say "AVISO: outros mods presentes: $nomes" "WARNING: other mods present: $nomes" 'Yellow'
  }
  $saves = @(Get-ChildItem -LiteralPath "$Steam\userdata" -Directory -ErrorAction SilentlyContinue | ForEach-Object { "$($_.FullName)\307780" } | Where-Object { Test-Path -LiteralPath $_ })
  if (-not $SemBackup -and -not $saves) { Fail 'saves não encontrados. Copie-os à mão e use -SemBackup.' 'saves not found. Copy them by hand and use -SemBackup.' }
  $atualiza = Test-Path -LiteralPath "$Pasta\MKXTag.asi"
  if ($Simular) { Say 'SIMULAÇÃO: tudo certo para instalar. Nada foi copiado.' 'DRY RUN: ready to install. Nothing was copied.' 'Green'; exit 0 }

  Assert-Writable $Pasta

  # 3) cópias de segurança, fora da pasta do jogo e do pacote
  if (-not $SemBackup) {
    $bk = Join-Path $Dados ('saves\' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss-fff'))
    foreach ($s in $saves) { $para = Join-Path $bk (Split-Path (Split-Path $s) -Leaf); New-Item -ItemType Directory -Force $para | Out-Null; Copy-Item -LiteralPath $s -Destination $para -Recurse }
    Say "Saves copiados para $bk" "Saves copied to $bk"
  }
  $volta = Backup-Mod $Pasta $Dados
  if ($volta) { Say "Versão anterior do mod guardada em $volta" "Previous mod version stored in $volta" }

  # 4) copiar; o carregador vai por último, porque sem ele o mod não carrega
  $mexeu = $true
  Copy-Item -LiteralPath "$PSScriptRoot\MKXTag.asi" -Destination $Pasta -Force
  $ini = "$Pasta\MKXTag.ini"
  if ((Test-Path -LiteralPath $ini) -and (Get-Sha $ini) -notin ($iniOriginais + $lista['MKXTag.ini'])) {
    $m = Merge-Ini $ini "$PSScriptRoot\MKXTag.ini"
    [IO.File]::WriteAllLines($ini, [string[]]$m.Linhas, (New-Object Text.UTF8Encoding $false))
    if ($m.Mantidas) { Say "Seus ajustes mantidos no INI: $($m.Mantidas -join ', ')" "Your INI settings were kept: $($m.Mantidas -join ', ')" }
  } else { Copy-Item -LiteralPath "$PSScriptRoot\MKXTag.ini" -Destination $Pasta -Force }
  if ($carregador -eq 'nenhum') { Copy-Item -LiteralPath "$PSScriptRoot\dinput8.dll" -Destination $Pasta }
  foreach ($n in 'MKXTag.asi', 'dinput8.dll') { if ((Get-Sha "$Pasta\$n") -ne $lista[$n]) { Fail "$n não foi copiado corretamente." "$n was not copied correctly." } }
  if ((Get-Sha "$Pasta\MK10.exe") -ne $ExeHash) { Fail 'o MK10.exe mudou durante a instalação.' 'MK10.exe changed during the installation.' }
  if ($atualiza) { Say "ATUALIZADO para a $Versao" "UPDATED to $Versao" 'Green' } else { Say 'INSTALADO' 'INSTALLED' 'Green' }
  Say 'Use a Steam em modo offline e só o Versus local. Para desfazer: remover.cmd ou restaurar.cmd.' 'Use Steam in offline mode and local Versus only. To undo: remover.cmd (remove) or restaurar.cmd (roll back).'
} catch {
  Say "CANCELADO: $($_.Exception.Message)" "CANCELLED: $($_.Exception.Message)" 'Red'
  if ($mexeu) {
    try { if ($volta) { Restore-Mod $volta $Pasta } else { Remove-Mod $Pasta }; Say 'A pasta do jogo voltou ao que era antes.' 'The game folder is back to its previous state.' 'Yellow' }
    catch { Say "Não foi possível desfazer: $($_.Exception.Message). Rode remover.cmd." "Could not undo: $($_.Exception.Message). Run remover.cmd." 'Red' }
  }
  if ($_.Exception -is [UnauthorizedAccessException] -or $_.Exception.InnerException -is [UnauthorizedAccessException]) { Say 'Sem permissão de escrita na pasta do jogo: rode instalar.cmd como administrador.' 'No write permission in the game folder: run instalar.cmd as administrator.' 'Yellow' }
  exit 1
}

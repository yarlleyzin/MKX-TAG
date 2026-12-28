# Remove o MKXTag por completo. Antes guarda log, INI e duplas em Documentos\MKXTag. Só apaga arquivos que são do mod.
param([string]$Pasta, [string]$Steam, [string]$Dados)
. "$PSScriptRoot\comum.ps1"
try {
  if (-not $Steam) { $Steam = Get-SteamPath }
  if (-not $Dados) { $Dados = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'MKXTag' }
  $Pasta = Resolve-Game $Pasta $Steam; Assert-Closed; Assert-Writable $Pasta
  $guardado = Backup-Mod $Pasta $Dados
  $antes = Get-Loader $Pasta
  Remove-Mod $Pasta
  if ($guardado) { Say "Cópia do mod, do log e dos ajustes: $guardado" "Copy of the mod, log and settings: $guardado" } else { Say 'O MKXTag não estava instalado.' 'MKXTag was not installed.' }
  if ($antes -eq 'outro') { Say 'dinput8.dll mantido: não é o deste pacote.' 'dinput8.dll kept: it is not from this package.' 'Yellow' }
  elseif ((Get-Loader $Pasta) -eq 'nosso') { Say 'dinput8.dll mantido: outro mod usa esse carregador.' 'dinput8.dll kept: another mod uses this loader.' 'Yellow' }
  Say 'REMOVIDO. Nenhum arquivo do jogo foi alterado.' 'REMOVED. No game file was changed.' 'Green'
} catch { Say "CANCELADO: $($_.Exception.Message)" "CANCELLED: $($_.Exception.Message)" 'Red'; exit 1 }

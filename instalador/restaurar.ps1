# Volta para a versão do MKXTag que estava instalada antes (cópias em Documentos\MKXTag\versoes). Não mexe nos saves.
#   -De <pasta da cópia>: escolhe a cópia; sem isso, usa a mais recente com um MKXTag.asi diferente do instalado.
param([string]$Pasta, [string]$Steam, [string]$Dados, [string]$De)
. "$PSScriptRoot\comum.ps1"
try {
  if (-not $Steam) { $Steam = Get-SteamPath }
  if (-not $Dados) { $Dados = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'MKXTag' }
  $Pasta = Resolve-Game $Pasta $Steam; Assert-Closed
  $agora = if (Test-Path -LiteralPath "$Pasta\MKXTag.asi") { Get-Sha "$Pasta\MKXTag.asi" } else { '' }
  if (-not $De) {
    $De = Get-ChildItem -LiteralPath "$Dados\versoes" -Directory -ErrorAction SilentlyContinue | Sort-Object Name -Descending |
      Where-Object { (Test-Path -LiteralPath "$($_.FullName)\MKXTag.asi") -and (Get-Sha "$($_.FullName)\MKXTag.asi") -ne $agora } | Select-Object -First 1 -ExpandProperty FullName
  }
  if (-not $De -or -not (Test-Path -LiteralPath "$De\MKXTag.asi")) { Fail 'não há versão anterior guardada. Para tirar o mod, use remover.cmd.' 'there is no previous version stored. To remove the mod, use remover.cmd.' }
  if ((Get-Loader $Pasta) -eq 'outro') { Fail 'há outro dinput8.dll na pasta do jogo. Nada foi alterado.' 'there is another dinput8.dll in the game folder. Nothing was changed.' }
  Assert-Writable $Pasta
  $atual = Backup-Mod $Pasta $Dados
  try { Restore-Mod $De $Pasta; if ((Get-Sha "$Pasta\MKXTag.asi") -ne (Get-Sha "$De\MKXTag.asi")) { Fail 'cópia incompleta.' 'incomplete copy.' } }
  catch { if ($atual) { Restore-Mod $atual $Pasta }; throw }
  Say "RESTAURADO de $De" "RESTORED from $De" 'Green'
} catch { Say "CANCELADO: $($_.Exception.Message)" "CANCELLED: $($_.Exception.Message)" 'Red'; exit 1 }

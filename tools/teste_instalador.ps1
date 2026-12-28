# Testa o pacote em uma instalacao falsa. $S = pasta temporaria com pk\ (pacote), steam\ e lib2\ (copia do MK10.exe).
param($S)
$ErrorActionPreference='Stop'; $g="$S\lib2\steamapps\common\MK10\Binaries\Retail"; $d="$S\dados"; $bad=0; $R=Split-Path $PSScriptRoot
Set-Content "$S\steam\steamapps\libraryfolders.vdf" ('"libraryfolders" { "0" { "path" "' + ("$S\steam" -replace '\\','\\') + '" } "1" { "path" "' + ("$S\lib2" -replace '\\','\\') + '" } }')
Set-Content "$S\lib2\steamapps\appmanifest_307780.acf" '"AppState" { "installdir"		"MK10" }'
function Run($n,[string[]]$a){ $o=& powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$S\pk\$n.ps1" -Steam "$S\steam" -Dados $d @a; $script:rc=$LASTEXITCODE; $script:out=$o -join "`n" }
function Ck($n,$ok){ if($ok){"PASS $n"}else{$script:bad++;"FAIL $n`n$script:out"} }
function Files{ (Get-ChildItem $g -File | Sort-Object Name | ForEach-Object Name) -join ',' }
function Sha($p){(Get-FileHash $p).Hash}
$exe=Sha "$g\MK10.exe"
Run instalar @('-Simular'); Ck 'acha o jogo em outra biblioteca; simulacao nao copia' ($rc -eq 0 -and (Files) -eq 'MK10.exe' -and -not (Test-Path $d))
Run instalar; Ck 'instalacao nova' ($rc -eq 0 -and (Files) -eq 'dinput8.dll,MK10.exe,MKXTag.asi,MKXTag.ini'); Ck 'saves copiados' ((Get-ChildItem "$d\saves" -Recurse -File).Name -eq 'a.sav')
Run remover; Ck 'remocao completa' ($rc -eq 0 -and (Files) -eq 'MK10.exe')
foreach($f in 'MKXTag.asi','MKXTag.ini','dinput8.dll'){Copy-Item "$R\backup\v0.0.8\dist\$f" $g}; Set-Content "$g\MKXTag_duplas.ini" 'x'
(Get-Content "$g\MKXTag.ini") -replace '^CpuSwap=1','CpuSwap=0' -replace '^HudX=96','HudX=200' | Set-Content "$g\MKXTag.ini"; Add-Content "$g\MKXTag.ini" 'SubZero=Slide'
Run instalar; $i=Get-Content "$g\MKXTag.ini"; Ck 'atualiza da 0.0.8 e mantem ajustes' ($rc -eq 0 -and $i -contains 'CpuSwap=0' -and $i -contains 'HudGap=4' -and -not ($i -match '^HudX') -and $i[-1] -eq 'SubZero=Slide' -and (Sha "$g\MKXTag.asi") -eq (Sha "$S\pk\MKXTag.asi") -and (Test-Path "$g\MKXTag_duplas.ini"))
Run instalar; Ck 'reinstalar nao muda nada' ($rc -eq 0 -and -not (Compare-Object $i (Get-Content "$g\MKXTag.ini")))
Run restaurar; Ck 'restaura a 0.0.8 com o INI dela' ($rc -eq 0 -and (Sha "$g\MKXTag.asi") -eq (Sha "$R\backup\v0.0.8\dist\MKXTag.asi") -and (Get-Content "$g\MKXTag.ini") -contains 'HudX=200')
Run restaurar; Ck 'e volta para a nova' ($rc -eq 0 -and (Sha "$g\MKXTag.asi") -eq (Sha "$S\pk\MKXTag.asi"))
# falha no meio: o asi do jogo travado para escrita
Run restaurar; $b=Files; $h=Sha "$g\MKXTag.ini"; $a0=Sha "$g\MKXTag.asi"; $l=[IO.File]::Open("$g\MKXTag.ini",'Open','Read','Read')
Run instalar; $l.Close(); Ck 'arquivo preso: para antes de mexer' ($rc -eq 1 -and (Files) -eq $b -and (Sha "$g\MKXTag.asi") -eq $a0 -and (Sha "$g\MKXTag.ini") -eq $h)
$q=[IO.File]::ReadAllText("$S\pk\instalar.ps1"); [IO.File]::WriteAllText("$S\pk\quebra.ps1",$q.Replace('  $ini = "$Pasta\MKXTag.ini"','  throw "falha provocada"'),(New-Object Text.UTF8Encoding $true))
Run quebra; Ck 'falha no meio: volta sozinho a 0.0.8' ($rc -eq 1 -and $out -match 'provocada' -and (Files) -eq $b -and (Sha "$g\MKXTag.asi") -eq $a0 -and (Sha "$g\MKXTag.ini") -eq $h)
Run remover; Run quebra; Ck 'falha em instalacao nova: pasta fica limpa' ($rc -eq 1 -and (Files) -eq 'MK10.exe')
Run remover; Run instalar; Ck 'e o pacote se recupera' ($rc -eq 0)
Run remover; foreach($f in 'MKXTag.asi','MKXTag.ini','dinput8.dll'){Copy-Item "$R\backup\v0.1.0\dist\$f" $g}; Run instalar; Ck 'atualiza da 0.1.0' ($rc -eq 0 -and (Sha "$g\MKXTag.asi") -eq (Sha "$S\pk\MKXTag.asi") -and (Sha "$g\MKXTag.ini") -eq (Sha "$S\pk\MKXTag.ini"))
Run restaurar; Ck 'e volta para a 0.1.0' ($rc -eq 0 -and (Sha "$g\MKXTag.asi") -eq (Sha "$R\backup\v0.1.0\dist\MKXTag.asi"))
Run remover; foreach($f in 'MKXTag.asi','MKXTag.ini','dinput8.dll'){Copy-Item "$R\backup\v0.1.1\dist\$f" $g}; Run instalar; Ck 'atualiza da 0.1.1' ($rc -eq 0 -and (Sha "$g\MKXTag.asi") -eq (Sha "$S\pk\MKXTag.asi") -and (Sha "$g\MKXTag.ini") -eq (Sha "$S\pk\MKXTag.ini"))
Run restaurar; Ck 'e volta para a 0.1.1' ($rc -eq 0 -and (Sha "$g\MKXTag.asi") -eq (Sha "$R\backup\v0.1.1\dist\MKXTag.asi"))
Run remover; Set-Content "$g\outro.asi" 'x'; Run instalar; Ck 'outro mod: para sem copiar' ($rc -eq 1 -and (Files) -eq 'MK10.exe,outro.asi'); Run instalar @('-PermitirOutrosMods'); Ck 'outro mod permitido' ($rc -eq 0); Run remover; Ck 'remocao deixa o carregador para o outro mod' ($rc -eq 0 -and (Files) -eq 'dinput8.dll,MK10.exe,outro.asi'); Remove-Item "$g\outro.asi","$g\dinput8.dll"
Set-Content "$g\MKXHook.asi" 'x'; Run instalar @('-PermitirOutrosMods'); Ck 'MKXHook sempre recusado' ($rc -eq 1 -and (Files) -eq 'MK10.exe,MKXHook.asi'); Remove-Item "$g\MKXHook.asi"
Set-Content "$g\dinput8.dll" 'x'; Run instalar; Ck 'outro dinput8 preservado' ($rc -eq 1 -and (Get-Content "$g\dinput8.dll") -eq 'x'); Run remover; Ck 'remover tambem o preserva' ($rc -eq 0 -and (Files) -eq 'dinput8.dll,MK10.exe'); Remove-Item "$g\dinput8.dll"
Copy-Item "$S\pk\MKXTag.asi" "$S\x"; Add-Content "$S\pk\MKXTag.asi" 'x'; Run instalar; Ck 'pacote adulterado recusado' ($rc -eq 1 -and (Files) -eq 'MK10.exe'); Copy-Item "$S\x" "$S\pk\MKXTag.asi" -Force
Ck 'MK10.exe intacto' ((Sha "$g\MK10.exe") -eq $exe)
Rename-Item "$g\MK10.exe" 'ok.bin'; Set-Content "$g\MK10.exe" 'x'; Run instalar; Ck 'outra versao do jogo recusada' ($rc -eq 1 -and -not (Test-Path "$g\MKXTag.asi")); Remove-Item "$g\MK10.exe"; Run instalar; Ck 'sem jogo: recusa' ($rc -eq 1); Rename-Item "$g\ok.bin" 'MK10.exe'
"falhas: $bad"

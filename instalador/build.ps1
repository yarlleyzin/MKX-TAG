# Monta dist\MKX-TAG-Setup.exe com o plugin, o INI e o carregador de dist\ dentro dele. Nao instala nada.
param([string]$Out = 'dist\MKX-TAG-Setup.exe', [string[]]$Extra = @())
$ErrorActionPreference = 'Stop'; Set-Location (Split-Path $PSScriptRoot)
$csc = Get-ChildItem "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\*\MSBuild\Current\Bin\Roslyn\csc.exe", "$env:ProgramFiles\Microsoft Visual Studio\2022\*\MSBuild\Current\Bin\Roslyn\csc.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $csc) { throw 'csc.exe nao encontrado (Visual Studio 2022 Build Tools)' }
$itens = 'MKXTag.asi', 'MKXTag.ini', 'dinput8.dll'
$h = $itens | ForEach-Object { '{ "' + $_ + '", "' + (Get-FileHash "dist\$_" -Algorithm SHA256).Hash + '" }' }
New-Item -ItemType Directory -Force cache\obj | Out-Null
[IO.File]::WriteAllText("$PWD\cache\obj\Hashes.cs", "partial class Mod { static readonly System.Collections.Generic.Dictionary<string, string> Hashes = new System.Collections.Generic.Dictionary<string, string> { $($h -join ', ') }; }")
$net = "$env:windir\Microsoft.NET\Framework64\v4.0.30319"
$r = 'mscorlib', 'System', 'System.Core', 'System.Drawing', 'System.Windows.Forms' | ForEach-Object { "/r:$net\$_.dll" }
$res = @($itens | ForEach-Object { "/res:dist\$_,$_" }) + '/res:instalador\fundo.jpg,fundo.jpg' + '/res:instalador\icone.ico,icone.ico'
& $csc.FullName /nologo /noconfig /nostdlib /target:winexe /platform:anycpu /optimize+ /deterministic /pathmap:"$PWD=." /warnaserror /langversion:7.3 /win32icon:instalador\icone.ico /win32manifest:instalador\app.manifest "/out:$Out" @r @res @Extra instalador\Mod.cs instalador\Janela.cs cache\obj\Hashes.cs
exit $LASTEXITCODE

<p align="center"><img src="docs/images/banner.png" alt="MKX TAG: Tag Team, local 2v2 combat. Mod de fãs não oficial" width="100%"></p>

<h1 align="center">MKX TAG</h1>
<p align="center"><b>Luta em duplas local, 2 contra 2, no Mortal Kombat XL para PC, escolhida no menu do próprio jogo.</b></p>

<p align="center">
<a href="../../releases"><img src="https://img.shields.io/badge/vers%C3%A3o-1.0.0_RC1-A92729?style=flat-square&labelColor=000000" alt="Versão 1.0.0 RC1"></a>
<a href="#requisitos"><img src="https://img.shields.io/badge/plataforma-Windows_x64_%C2%B7_Steam-555555?style=flat-square&labelColor=000000" alt="Plataforma: Windows x64, Steam"></a>
<a href="#requisitos"><img src="https://img.shields.io/badge/modo-s%C3%B3_offline-555555?style=flat-square&labelColor=000000" alt="Só offline"></a>
<a href="#segurança"><img src="https://img.shields.io/badge/VirusTotal-ZIP_0/68_%C2%B7_plugin_1/70-555555?style=flat-square&labelColor=000000" alt="Resultados no VirusTotal"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/licen%C3%A7a-MIT-555555?style=flat-square&labelColor=000000" alt="Licença MIT"></a>
</p>

<p align="center"><a href="README.md">English</a> | Português</p>

<p align="center"><a href="https://github.com/user-attachments/assets/87bac18b-e665-4762-abc5-6b6560991b4e"><img src="docs/images/trailer.png" alt="Assistir ao trailer" width="720"></a><br><sub>Clique para assistir ao trailer (54 s, gameplay real).</sub></p>

> **Versão candidata.** A Luta em Duplas foi jogada em partidas completas contra a CPU. O modo para dois jogadores e a Luta Única com o mod instalado ainda precisam ser testados na 1.0.0 RC1. Veja [o que já foi testado](#o-que-já-foi-testado).

O MKX TAG coloca **Luta em Duplas** logo abaixo de **Luta Única** no menu do Mortal Kombat XL. Em Luta Única você joga o original. Em Luta em Duplas entram quatro lutadores: troque no meio da luta, chame o parceiro para uma assistência ou corte um golpe com o Tag Cancel e deixe o parceiro terminar o combo.

É um mod de fã, gratuito e não oficial. Funciona só offline, não altera nenhum arquivo do jogo e sai por completo.

## Índice
[Veja em ação](#veja-em-ação) · [Bônus: 60 fps](#bônus-x-ray-a-60-fps) · [Recursos](#recursos) · [Requisitos](#requisitos) · [Instalar](#instalar) · [Controles](#controles) · [Como funciona](#como-funciona-a-luta-em-duplas) · [Testado](#o-que-já-foi-testado) · [Segurança](#segurança) · [Limitações](#limitações-conhecidas) · [Perguntas](#perguntas-frequentes) · [Erros](#relatar-erros) · [Mudanças](CHANGELOG.md) · [Créditos](#créditos-e-dependências)

## Veja em ação
Tudo gravado na versão 1.0.0 RC1, contra a CPU. O jogo está em português.

| | |
|---|---|
| <img src="docs/media/swap.gif" width="400" alt="Troca"><br>**Troca.** Outro lutador entra no meio da luta. | <img src="docs/media/assist.gif" width="400" alt="Assistência"><br>**Assistência.** O parceiro entra, bate e sai. |
| <img src="docs/media/tag-cancel.gif" width="400" alt="Tag Cancel"><br>**Tag Cancel.** Corte o golpe e deixe o parceiro continuar o combo. | <img src="docs/media/xray-60fps.gif" width="400" alt="Bônus: X-Ray a 60 fps"><br>**Bônus: X-Ray a 60 fps.** Este GIF tem 18 fps; veja a fluidez no trailer. |
| <img src="docs/images/menu.jpg" width="400" alt="Luta em Duplas no menu do jogo"><br>Luta em Duplas no menu do jogo | <img src="docs/images/team-panel.jpg" width="400" alt="Escolha do parceiro, da skin e da variação"><br>Escolha do parceiro, da skin e da variação |
| <img src="docs/images/hud.jpg" width="400" alt="Duas barras de vida e aviso de assistência pronta"><br>Duas barras de vida e aviso de assistência pronta | <img src="docs/images/three-fighters.jpg" width="400" alt="Três lutadores na tela durante uma assistência"><br>Três lutadores na tela durante uma assistência |

## Bônus: X-Ray a 60 fps
No jogo original, X-Ray e Fatality rodam a 30 quadros por segundo. Na Luta em Duplas, o mod desenha essas cenas a **60 quadros reais**, sem mudar a velocidade e sem Frame Generation. Em um X-Ray gravado na 1.0.0 RC1, os 360 quadros conferidos em 6 segundos eram todos diferentes.

É um extra, não uma exigência. Você controla pela linha `XRay60` do `MKXTag.ini`:

| Valor | Efeito |
|---|---|
| `0` | Desligado, como no original |
| `1` | Só na Luta em Duplas (padrão) |
| `2` | Em todos os modos offline |

## Recursos
- **Opção de verdade no menu.** Luta em Duplas é um item a mais no menu do jogo, para um jogador contra a CPU e para dois no mesmo PC.
- **Quatro lutadores por partida**, com skin e variação de cada um.
- **Duas barras de vida por equipe**, uma embaixo da outra, feitas com peças da interface do jogo.
- **Vida individual.** Quando um cai, o parceiro entra. O round acaba com a equipe inteira no chão ou no fim do tempo.
- **Assistências** para 33 personagens.
- **Tag Cancel** para continuar o combo com o parceiro.
- **CPU que joga em dupla** e segue a dificuldade do jogo.
- **Bônus: X-Ray e Fatality em 60 quadros reais** na Luta em Duplas, sem Frame Generation. [Detalhes](#bônus-x-ray-a-60-fps).
- **Revanche** com o mesmo modo e as mesmas equipes.
- **Instalador seguro**: acha o jogo, confere a versão, copia os saves, volta de versão e remove tudo.

## Requisitos
| | |
|---|---|
| Jogo | Mortal Kombat XL na Steam |
| Versão | `MK10.exe` build **5780873** (SHA-256 `769de6179d1d564e1980cdca0de47c3472d335bbcca106937ec0a51d83601cd8`) |
| Sistema | Windows 64 bits |
| Modo | Versus local, com a Steam offline |

Em qualquer outra versão do executável o instalador recusa e o mod se desliga sozinho.

## Instalar
1. Baixe o `MKXTag-v1.0.0-RC.zip` na página de [Releases](../../releases).
2. Extraia o ZIP inteiro em uma pasta e feche o jogo.
3. Dê dois cliques em **`instalar.cmd`**.

O instalador acha o jogo em qualquer biblioteca da Steam, confere a versão, procura conflitos e copia os saves antes de mexer em algo. Se falhar no meio, desfaz tudo.

| Arquivo | Faz |
|---|---|
| `instalar.cmd` | Instala ou atualiza, mantendo seus ajustes |
| `instalar.cmd -Simular` | Só confere, sem copiar |
| `instalar.cmd -Pasta "D:\...\MK10\Binaries\Retail"` | Usa esta pasta do jogo |
| `restaurar.cmd` | Volta à versão anterior do mod |
| `remover.cmd` | Remove tudo |

### Desinstalar
Feche o jogo e abra `remover.cmd`. À mão: apague `MKXTag*` e `dinput8.dll` da pasta do `MK10.exe`. Não há arquivo do jogo para restaurar.

## Controles
| | Teclado P1 | Teclado P2 | Controle |
|---|---|---|---|
| Trocar de lutador | F6 | F7 | R3 |
| Chamar assistência | F8 | F9 | L3 |
| Tag Cancel | F6 logo após acertar | F7 logo após acertar | R3 logo após acertar |
| Reabrir o painel das duplas | F6 | F7 | R3 |

No painel: direcional escolhe, A ou R3 confirma, B cancela. Todas as teclas mudam no `MKXTag.ini`.

## Como funciona a Luta em Duplas
1. Em **Um Jogador** ou **Versus**, escolha **Luta em Duplas**.
2. Escolha o titular na tela normal de personagens. O painel do parceiro abre sozinho.
3. Lute. A barra de vida de cima é de quem está na tela; a mais fina, embaixo, é da reserva.

**Troca:** no chão e sem estar apanhando. Há uma espera curta entre trocas, e quem foi derrotado não volta no mesmo round.

**Assistência:** o parceiro aparece, dá um golpe especial e sai, e você segue no controle. Recarrega em 8 segundos. Ela nunca dá o golpe final, então o Finish Him é seu.

**Tag Cancel:** acerte um golpe e troque em até um terço de segundo. O golpe é cortado, o rival fica preso por um instante e o parceiro continua o combo. É uma troca por combo, com a redução de dano do próprio jogo.

Voltar ao menu limpa o modo. O guia completo, com o golpe de assistência de cada personagem, está no [manual](docs/MANUAL.pt-BR.md).

## O que já foi testado
| Recurso | Bancada | Visto em luta |
|---|---|---|
| Trocas, 2 contra 2, vida individual, entrada do parceiro | Sim | Sim |
| Tag Cancel e combos em dupla | Sim | Sim |
| Finish Him e Fatality | Sim | Sim, na 1.0.0 RC1 |
| Round decidido pelo tempo | Sim | Sim, na 1.0.0 RC1 |
| Revanche | Sim | Em versões anteriores; não repetida na 1.0.0 RC1 |
| Assistências | Sim | Só alguns personagens |
| Luta em Duplas no menu, um jogador contra a CPU | Sim | Sim, na 1.0.0 RC1 |
| Painel das duplas abrindo sozinho | Sim | Sim, na 1.0.0 RC1 |
| Duas barras de vida e aviso de assistência | Sim | Sim, na 1.0.0 RC1, em 1080p |
| X-Ray a 60 fps | Sim | Sim, na 1.0.0 RC1 |
| Luta em Duplas no menu, dois jogadores | Sim | **Ainda não** |
| Luta Única com o mod instalado | Sim | **Ainda não**, na 1.0.0 RC1 |

Na sessão gravada da 1.0.0 RC1 (duas partidas, quatro rounds, um só computador), o log do mod mostra mediana de 60 quadros por segundo em luta, menor leitura de 58,8 e um engasgo máximo de 80 ms, perto de uma troca.

A bancada roda o código do mod sobre uma imagem do executável real, fora do jogo. Ela não prova a aparência nem a sensação de jogo. O que falta está na [lista de testes manuais](docs/MANUAL-TESTS.md).

## Segurança
Arquivos verificados no VirusTotal em 28/12/2026 (UTC):

| Arquivo | Detecções | SHA-256 |
|---|---|---|
| `MKXTag-v1.0.0-RC.zip` | [0 / 68](https://www.virustotal.com/gui/file/7237e9b849ed8e84070bf63630730440b4884f4428a0ba89ebbe09002d3fb347) | `7237e9b849ed8e84070bf63630730440b4884f4428a0ba89ebbe09002d3fb347` |
| `MKXTag.asi` | [1 / 70](https://www.virustotal.com/gui/file/870edc9afad6dad32c7b317d81c682fd2f95b5b3ceee0a85808ea2f4a13712d2) | `870edc9afad6dad32c7b317d81c682fd2f95b5b3ceee0a85808ea2f4a13712d2` |
| `dinput8.dll` | [0 / 70](https://www.virustotal.com/gui/file/badc560e509eb3dc416b9c0aa9d17541ab297fb38d2fdfae52d9699d8c8aed1b) | `badc560e509eb3dc416b9c0aa9d17541ab297fb38d2fdfae52d9699d8c8aed1b` |

**Sobre a detecção:** o ZIP passou limpo, mas a Microsoft marca o plugin que está dentro dele, o `MKXTag.asi`, como `Trojan:Win32/Wacatac.B!ml`. O final `!ml` indica um veredito de aprendizado de máquina, não uma assinatura de um vírus conhecido. O arquivo não tem assinatura digital, é novo e instala ganchos na memória do jogo, o que pode parecer suspeito. A auditoria do código não achou acesso à rede, criação de processos, alteração do registro nem acesso a outros programas. As máquinas de teste do VirusTotal registraram consultas de DNS do Microsoft Office, da DigiCert e da Akamai; o plugin não importa nenhuma biblioteca de rede, então entendemos que é tráfego da própria máquina de teste. Achamos que é um falso positivo, mas a Microsoft ainda não revisou o arquivo.

O Microsoft Defender pode avisar ou pôr o arquivo em quarentena. Nenhuma verificação garante segurança total: confira o SHA-256, leia o código ou [compile você mesmo](#compilar). Se não se sentir seguro, não instale.

## Limitações conhecidas
- Quando o Ermac entra na luta, um rastro verde pode atravessar a tela por cerca de meio segundo.
- Só a versão da Steam indicada acima. Só local e offline.
- Não funciona com o MKXHook, que altera o mesmo ponto do jogo.
- Os textos do HUD e do painel estão só em português.
- Ferra/Torr só tem assistência na variação Lackey.
- Assistências corpo a corpo podem errar se o rival estiver longe.
- Foram medidos engasgos curtos (menos de 0,1 s) em algumas trocas.
- Golpes fixados na tela pelo menu de pausa podem cobrir o nome da reserva.
- O `MKXTag.asi` não tem assinatura digital, e o Microsoft Defender pode acusá-lo. Veja [Segurança](#segurança).

## Perguntas frequentes
**Funciona online?** Não, e nem vai. Use com a Steam em modo offline.

**Libera personagens, skins ou DLC?** Não. O painel lista só o que você tem.

**Mexe nos saves ou nas conquistas?** O mod nunca escreve nos saves. Mesmo assim, o instalador faz uma cópia.

**A Luta Única é mesmo a original?** Sim. Nela o mod não mostra painel, não lê teclas, não carrega reserva e não desenha HUD.

**A opção Luta em Duplas não apareceu.** O mod não mexe no menu se ele não for exatamente o esperado. Mande o log. Enquanto isso, `NativeMenu=0` no `MKXTag.ini` permite escolher o modo no painel da tela de personagens.

**Dá para jogar 2 contra 1?** Sim, com `Mode=2v1` no `MKXTag.ini`.

**Posso usar com outros mods?** O instalador para quando acha um. `-PermitirOutrosMods` pula essa checagem, por sua conta.

## Relatar erros
1. Feche o jogo e copie o `MKXTag.log` da pasta do `MK10.exe` **antes** de abrir de novo. Ele é recriado a cada abertura.
2. Abra uma issue com o modelo de erro.
3. Conte o modo, os quatro lutadores e se dá para repetir.

Nunca anexe arquivos do jogo nem saves.

## Compilar
É preciso ter o Visual Studio 2022 Build Tools (C++ x64). Rode `src/build.bat`: ele cria `dist/MKXTag.asi` e não instala nada. As ferramentas de `tools/` leem a sua própria cópia do jogo e não são necessárias para compilar. Veja o [CONTRIBUTING.md](CONTRIBUTING.md).

## Créditos e dependências
| Componente | Autor | Licença | Uso |
|---|---|---|---|
| [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) x64 v10.1.4 | ThirteenAG | MIT | `dinput8.dll` no ZIP, sem alterações |

O plugin usa só bibliotecas do Windows. Detalhes em [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licença
O código próprio deste projeto usa a [licença MIT](LICENSE). Ela não cobre nomes, logos ou símbolos de Mortal Kombat nem arquivos do jogo. O Ultimate ASI Loader mantém a sua própria licença MIT.

## Projeto não oficial
O MKX TAG é um projeto de fã, sem ligação, aprovação ou suporte de Warner Bros. Games, NetherRealm Studios ou Valve. Mortal Kombat e os nomes relacionados são marcas de seus donos e aparecem aqui só para dizer a qual jogo o mod se destina. Este repositório não contém arquivos do jogo. É preciso ter a sua própria cópia.

# MKX TAG 1.0.0 RC1

Tag **2 contra 2** no **Versus local** do Mortal Kombat XL (Steam), escolhido no menu do próprio jogo:

- **Luta Única**: o jogo original, sem nada do mod.
- **Luta em Duplas**: quatro lutadores, duas barras de vida por equipe, trocas, assistências e Tag Cancel.

**É uma versão candidata, ainda sem validação final.** Já vistos em luta, em versões anteriores: trocas, 2 contra 2, algumas assistências, Tag Cancel, entrada do parceiro após o nocaute, Finish Him e revanche. Na 1.0.0 RC1, a Luta em Duplas já foi aberta pelo menu e jogada contra a CPU. **Falta confirmar em jogo:** o modo para dois jogadores, a Luta Única com o mod instalado e a maioria das assistências. O Microsoft Defender pode acusar o `MKXTag.asi`, que não tem assinatura digital; veja as perguntas frequentes na página do projeto.

Mod de fã, gratuito e não oficial. Sem ligação com Warner Bros. Games, NetherRealm Studios ou Valve.

## Antes de instalar
- Só funciona no `MK10.exe` da Steam, build 5780873. Em outra versão o instalador recusa e o mod se desliga sozinho.
- Use a Steam em **modo offline** e só modos locais. Não entre em partidas online com o mod instalado.
- Não use com o MKXHook: os dois alteram o mesmo ponto do jogo.
- O mod não libera personagens, trajes nem DLC, e não altera nenhum arquivo do jogo.

## Instalar ou atualizar
1. Extraia o ZIP inteiro, feche o jogo e abra o **`MKX-TAG-Setup.exe`**.
2. Clique em **Instalar**.

Ele acha o jogo em qualquer biblioteca da Steam, confere a versão, procura conflitos, copia os saves e a versão antiga do mod e só então instala. Se algo falhar no meio, desfaz. Ao atualizar, mantém o que você mudou no INI e a dupla salva.

- Jogo não encontrado: clique em **Pasta do jogo** e escolha o `MK10.exe`.
- Instalar à mão: copie os três arquivos da pasta `mod` para a pasta do `MK10.exe`.
- Sem permissão de escrita: abra o instalador como administrador.
- As cópias ficam em `Documentos\MKXTag` (`saves` e `versoes`). O mod nunca escreve nos saves; a cópia é só garantia.
- O `dinput8.dll` é o **Ultimate ASI Loader x64 v10.1.4**, de ThirteenAG (licença MIT em `dinput8-LICENCA.txt`), sem alterações.
- Os arquivos não têm assinatura digital, então o Windows ou o antivírus pode avisar. Confira os hashes em `SHA256SUMS.txt`.

**Voltar à versão anterior:** botão **Versão anterior**. **Remover tudo:** botão **Remover**. À mão: apague da pasta do `MK10.exe` os arquivos `MKXTag*` e o `dinput8.dll`. Não há arquivo do jogo para restaurar.

## Escolher o modo
| Menu do jogo | Opção nova | Para |
|---|---|---|
| Um jogador | **Luta em Duplas**, logo abaixo de Luta Única | Lutar contra a CPU |
| Versus | **Luta em Duplas**, logo abaixo de Luta Única | Dois jogadores no mesmo PC |

- O painel das duplas abre sozinho na tela de personagens. Não é preciso mexer no INI nem apertar tecla especial.
- A **revanche** mantém o modo e as equipes. Voltar ao menu limpa tudo.
- Com o jogo em inglês ou outro idioma, a opção aparece como `TAG TEAM`.
- Se o menu do jogo não for exatamente o esperado, o mod não mexe nele: só a Luta Única aparece e o motivo fica no `MKXTag.log`. Nesse caso, `NativeMenu=0` volta ao jeito da 0.1.1, com o modo escolhido no painel.

## Controles
| | Teclado | Controle |
|---|---|---|
| Trocar no P1 | F6 | R3 do controle do P1 |
| Trocar no P2 | F7 | R3 do controle do P2 |
| Assistência do P1 | F8 | L3 do controle do P1 |
| Assistência do P2 | F9 | L3 do controle do P2 |

R3 é apertar o analógico direito e L3, o esquerdo. O mod lê o controle que o jogo ligou a cada jogador, então um nunca troca o lutador do outro. Os dois podem trocar ao mesmo tempo: a segunda troca sai 0,1 s depois.

A troca só é aceita com o round em andamento, no chão, sem estar reagindo a golpe nem em X-Ray. Ela também espera 1 s depois que a luta começa e 0,8 s entre trocas da mesma equipe. Quem foi derrotado não volta no mesmo round. Um pedido feito antes da hora fica guardado por 2 s; se não der, o log mostra `troca negada` e o motivo.

## HUD da dupla
Cada lado tem duas barras de vida. A de cima, do jogo, é de quem está lutando. A de baixo, mais fina, é da reserva. Embaixo do seu nome aparecem o nome e a variação da reserva.

**Assistência:** a barrinha perto do fôlego enche enquanto ela recarrega. Quando fica pronta, a barrinha dá um clarão e o texto `ASSIST PRONTA` pulsa três vezes. `TAG CANCEL` e os acertos da dupla aparecem nesse mesmo lugar.

**Nocaute:** a barra do derrotado escurece, mostra `NOCAUTE` e perde o indicador de assistência até o próximo round.

O HUD é montado com peças da própria interface do jogo. Em Luta em Duplas, o ícone, os nomes e o fôlego originais descem um pouco para dar lugar à segunda barra. Na Luta Única nada muda.

- `HudGap` no `MKXTag.ini` muda o espaço entre as barras (0 a 9).
- `Hud=0` desliga só o HUD. Se ele falhar, desliga-se sozinho e o Tag continua; o motivo fica no `MKXTag.log`.
- Se você fixar golpes na tela pelo menu de pausa, a lista pode ficar por cima do nome da reserva.

## Montar as duplas
Em Luta em Duplas, o painel de cada jogador abre sozinho na tela de personagens. Para mudar depois, aperte **R3** (ou F6 no P1, F7 no P2):

| Botão | Faz |
|---|---|
| Cima e baixo | Escolhe a linha: Reserva, Skin, Variação |
| Esquerda e direita | Muda o valor; segure para passar rápido |
| A, ou R3 de novo | Confirma |
| B | Cancela sem mudar nada |

- O **titular**, a skin e a variação dele continuam na tela normal do jogo.
- O painel mostra só lutadores e skins liberados e instalados no seu jogo.
- Para jogar 2 contra 1, use `Mode=2v1` no INI.
- Contra a **CPU**, o painel do P1 ganha a linha Equipe, para montar também a dupla dela. F7 abre direto nela.
- Com o painel aberto, o jogo não recebe os botões daquele jogador.
- A última dupla confirmada fica guardada em `MKXTag_duplas.ini`, na pasta do jogo, e volta quando você abrir de novo. Ela vale no lugar das reservas do `MKXTag.ini`. Para esquecer, apague esse arquivo ou use `RememberTeams=0`.

## Assistências
Aperte F8, F9 ou L3: a reserva aparece atrás do seu lutador, dá um golpe especial dela e volta ao banco. Você continua no controle do titular.

- Cada equipe tem o próprio intervalo de 8 s (`AssistCooldownTicks`).
- Um pedido fora de hora espera até 2 s: durante uma troca, X-Ray, agarrão, com você apanhando ou com os dois lutadores no ar.
- Reserva derrotada não ajuda. A reserva não leva dano durante a assistência; o seu lutador continua levando.
- **A assistência não dá o golpe final.** Contra o último adversário de pé ela para com um fio de vida, e o Finish Him fica com você. O seu golpe finaliza a qualquer momento, até com a reserva em campo.
- Pedir uma troca durante a assistência funciona: ela sai assim que a reserva voltar.
- `Assists=0` desliga só as assistências; trocas, HUD e painel continuam iguais.

| Personagem | Nome no INI | Golpe (o segundo entra se faltar o primeiro) |
|---|---|---|
| Scorpion | `Scorpion` | Teleport; com a variação 2 (`Scorpion2`), Fireball |
| Sub-Zero | `SubZero` | IceBall, Slide |
| Reptile | `Reptile` | Acidspit, Slide |
| Raiden | `Raiden` | ShockProjectile |
| Liu Kang | `LiuKang` | LKFireball, FlyingSidekick |
| Kung Lao | `KungLao` | HatToss, Spin |
| Johnny Cage | `JohnnyCage` | HighProjectile, ShadowKick |
| Cassie Cage | `CageJr` | GunShot |
| Sonya | `Sonya` | Projectile |
| Jax | `Jax` | Projectile, DashPunch |
| Kano | `Kano` | BladeThrow |
| Mileena | `Mileena` | SaiShot |
| Kitana | `Kitana` | FanToss |
| Ermac | `Ermac` | BurstShot |
| Quan Chi | `QuanChi` | SkullThrow |
| Tremor | `Tremor` | Projectile |
| Jason | `Jason` | Closeline |
| Alien | `Alien` | TailFlip |
| Kotal Kahn | `Aztec` | SunStone |
| Bo' Rai Cho | `BoRaiChoDLC` | GasBlast, TumbleKicks |
| Goro | `Goro` | FistBall |
| Jacqui | `JaxJr` | ChargeCutter, LeapAttack |
| Takeda | `KenshiJr` | TornadoKick |
| Kenshi | `Kenshi` | SpinningTornado |
| Kung Jin | `KungLaoJr` | StraightShot, FlyKick |
| D'Vorah | `LadyBug` | BugShot, OvipositorRush |
| Leatherface | `LeatherFace` | ChainSpin, LowSweep |
| Erron Black | `Nomad` | Grenade, Slide |
| Predator | `Predator` | DiscThrow |
| Shinnok | `Shinnok` | AmuletProjectile |
| Tanya | `TanyaDLC` | LowDrill, OverheadFlip |
| Triborg | `Triborg` | IceBall, Slide; Sektor (`Triborg1`) Missile, Cyrax (`Triborg2`) Bomb, Smoke (`Triborg3`) SmokeBomb |
| Ferra/Torr | `MasterMale3` | Só na variação Lackey: BowlGirlTrait, GirlTossTrait |

Nas outras duas variações, Ferra/Torr mostra `INDISPONÍVEL`: todo especial de chão envolve Ferra, que o jogo prende ao titular.

Nos golpes corpo a corpo (Jason, Alien, Jacqui, Takeda, Kenshi, Leatherface, Tanya, Ferra/Torr e os `Slide`), se o rival estiver longe, a reserva entra até 90 unidades à frente do seu lutador. Muito longe, o golpe ainda erra. `AssistContactForward=0` volta ao jeito antigo.

Para trocar um golpe, escreva na seção `[AssistMoves]` do INI, por exemplo `SubZero=Slide`. `SubZero=0` tira a assistência dele. O mod só usa golpes que o personagem tenha de fato; se o nome estiver errado, o log avisa.

## Tag Cancel
Acerte um golpe e aperte a troca (F6, F7 ou R3): o golpe é cortado, o parceiro entra logo atrás e você continua o combo com ele.

- Só vale com **acerto de verdade**, até 20 ticks (0,33 s) depois dele. No vazio ou na defesa, a troca espera o golpe terminar.
- Você pode apertar um pouco antes: se o golpe acertar, a troca sai.
- É **uma troca por combo**. O contador, o dano e a redução de dano são os do próprio jogo.
- Não funciona em X-Ray, agarrão, no ar nem apanhando.
- `TagCancel=0` desliga só isso; uma troca pedida durante um golpe passa a esperar ele acabar.
- O HUD mostra `TAG CANCEL` e, no fim, quantos acertos a dupla fez.
- O rival fica preso no golpe por mais 12 ticks (0,2 s) e o parceiro entra mais perto quando ele foi empurrado. `TagCancelHoldTicks` muda esse tempo (0 a 20); com 0, o rival não fica preso a mais.
- `TagCancelWindowTicks` muda a janela e `ComboSwapLimit` (1 a 3), as trocas por combo.

Exemplo: encoste no rival, soco da frente, R3 e soco da frente, soco de trás com o parceiro.

## CPU
Contra o computador, a CPU usa os mesmos recursos que você, com os mesmos intervalos e limites. Ela segue a **dificuldade escolhida no jogo**: nos níveis altos reage mais rápido e usa mais o Tag. Não ganha vida, dano nem proteção.

- `CpuSwap=1`: sai com pouca vida, se o parceiro estiver melhor. Espera de 5 a 15 s entre trocas e faz no máximo 3 seguidas.
- `CpuAssist=1`: chama a reserva, mais vezes quando acertou um golpe.
- `CpuTagCancel=1`: às vezes troca no meio de um combo que acertou.
- Cada linha com `0` desliga só aquela parte. Ela nunca age por um jogador humano.

## Imagem e diagnóstico
- `XRay60=1` (padrão) desenha X-Ray, Fatality e introduções em 60 quadros reais em Luta em Duplas, sem mudar a velocidade e sem Frame Generation. `2` faz o mesmo em qualquer modo offline. Se engasgar, use `0`.
- `Diagnostics=1` grava `MKXTag_desempenho.csv`: quadros por segundo, engasgos e memória a cada 10 s. Com `0`, nada é medido.

## Se algo der errado
Mude **uma** opção por vez no `MKXTag.ini`, com o jogo fechado:

| Problema | Opção |
|---|---|
| Opção do menu ou erro no menu | `NativeMenu=0` |
| HUD estranho ou erro ao entrar na luta | `Hud=0` |
| Painel de seleção | `TeamSelect=0` |
| HUD e painel juntos | `Interface=0` |
| Combo ou troca no meio do golpe | `TagCancel=0` |
| Assistência | `Assists=0` |
| CPU | `CpuSwap=0`, `CpuAssist=0`, `CpuTagCancel=0` |
| 2 contra 2 não carrega | `MirrorPrimaryAssets=0`; depois `Mode=2v1` |
| Parceiro entra fora da câmera | `EnterFromSide=0` |
| Tudo | `Enabled=0` |

## Relatar um problema
1. Feche o jogo e copie o `MKXTag.log` da pasta do `MK10.exe` **antes** de abrir de novo: ele é recriado a cada abertura.
2. Conte o que aconteceu, em que modo, quais eram os quatro lutadores e se dá para repetir.
3. Diga o que mudou no INI e quais outros mods estão instalados. Uma foto ou vídeo ajuda.

Não envie saves nem arquivos do jogo.

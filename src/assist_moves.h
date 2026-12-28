// Golpes de assistencia por lutador ou variacao. Os nomes sao os das funcoes reais dos scripts do jogo (sem "pFunc"):
// cada um foi conferido por tools/moves.py como especial de chao em TODOS os trajes do lutador. Nada aqui e suposto.
// Em jogo o nome vira hash e so vale se o proprio lutador tiver esse comando registrado; senao tenta o seguinte.
// Preferencia: projeteis e golpes diretos. Agarroes, puxoes, armadilhas e posturas ficam de fora, e tambem os que leem o
// botao de amplificar no meio do golpe (o botao e do lutador principal). Conferido no codigo dos scripts por tools/mko.py.
// Ferra/Torr (MasterMale): so a variacao Lackey (MasterMale3), em que Torr luta sozinho e tem golpes proprios, sem a segunda
// lutadora. Nas outras duas todo especial de chao envolve Ferra, que o jogo prende ao titular; ficam sem assistencia.
#pragma once
struct AssistMove { const char *who, *moves; };
constexpr AssistMove kAssistMoves[] = {
    { "Scorpion2", "Fireball" },                       // variacao: so existe com ela
    { "Scorpion", "Teleport" }, { "SubZero", "IceBall,Slide" }, { "Reptile", "Acidspit,Slide" }, { "Raiden", "ShockProjectile" },
    { "LiuKang", "LKFireball,FlyingSidekick" }, { "KungLao", "HatToss,Spin" }, { "JohnnyCage", "HighProjectile,ShadowKick" }, { "CageJr", "GunShot" },
    { "Sonya", "Projectile" }, { "Jax", "Projectile,DashPunch" }, { "Kano", "BladeThrow" }, { "Mileena", "SaiShot" },
    { "Kitana", "FanToss" }, { "Ermac", "BurstShot" }, { "QuanChi", "SkullThrow" }, { "Tremor", "Projectile" },
    { "Jason", "Closeline" }, { "Alien", "TailFlip" }, { "Aztec", "SunStone" }, { "BoRaiChoDLC", "GasBlast,TumbleKicks" }, { "Goro", "FistBall" },
    { "JaxJr", "ChargeCutter,LeapAttack" }, { "KenshiJr", "TornadoKick" }, { "Kenshi", "SpinningTornado" }, { "KungLaoJr", "StraightShot,FlyKick" },
    { "LadyBug", "BugShot,OvipositorRush" }, { "LeatherFace", "ChainSpin,LowSweep" }, { "Nomad", "Grenade,Slide" }, { "Predator", "DiscThrow" },
    { "Shinnok", "AmuletProjectile" }, { "TanyaDLC", "LowDrill,OverheadFlip" },
    { "Triborg1", "Missile" }, { "Triborg2", "Bomb" }, { "Triborg3", "SmokeBomb" }, { "Triborg", "IceBall,Slide" },   // cada variacao e um lutador
    { "MasterMale3", "BowlGirlTrait,GirlTossTrait" },
};
// Corpo a corpo: golpes cujo codigo nao cria projetil (tools/audit_assists.py) e dois que avancam com o corpo (LeapAttack, Slide).
// Teleport e BurstShot ficam fora: os dois alcancaram o rival em jogo a partir da posicao normal.
constexpr const char* kContactMoves[] = { "Slide", "FlyingSidekick", "Spin", "ShadowKick", "DashPunch", "Closeline", "TailFlip", "TumbleKicks", "ChargeCutter", "LeapAttack",
    "TornadoKick", "SpinningTornado", "FlyKick", "OvipositorRush", "ChainSpin", "LowSweep", "LowDrill", "OverheadFlip", "BowlGirlTrait", "GirlTossTrait" };

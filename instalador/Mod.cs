// Regras do instalador. So acrescenta arquivos do mod a pasta do MK10.exe; nenhum arquivo do jogo e alterado.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.Win32;

class Aviso : Exception { public Aviso(string m) : base(m) { } }                                  // recusa esperada, com texto para o usuario
class Pergunta : Aviso { public string Tipo; public Pergunta(string tipo, string m) : base(m) { Tipo = tipo; } }   // o usuario pode aceitar e seguir

partial class Mod
{
    public const string Versao = "1.0.0 RC1";
    const string ExeHash = "769DE6179D1D564E1980CDCA0DE47C3472D335BBCCA106937EC0A51D83601CD8";    // MK10.exe da Steam, build 5780873
    const string DllHash = "BADC560E509EB3DC416B9C0AA9D17541AB297FB38D2FDFAE52D9699D8C8AED1B";    // Ultimate ASI Loader x64 v10.1.4
    static readonly string[] DoMod = { "MKXTag.asi", "MKXTag.ini", "MKXTag_duplas.ini", "MKXTag.log", "MKXTag_desempenho.csv" };
    static readonly string[] Pacote = { "MKXTag.asi", "MKXTag.ini", "dinput8.dll" };
    // DLLs que outros mods usam para entrar no jogo; o original nao traz nenhuma
    static readonly string[] Proxies = { "dxgi.dll", "d3d11.dll", "dsound.dll", "version.dll", "winmm.dll", "wininet.dll", "winhttp.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    // INIs originais das versoes anteriores: se o do jogo for um deles, nao ha ajuste do usuario a manter
    static readonly string[] IniOriginais = {
        "DDFF134807349594BEDBDE6034BCF4A7131BF2477DBC2B576911B1AE6D429F1D", "8CDA8041234AE8F7AC80DCBE6513073841FB19A8A386B3CDB77BB661D9C7D00E",
        "5894096902158E434E1BDDEA53B7D0651F425214EB236F07649EAC8CEB8D08FF", "7EA01D7A312ECDD954ADEC2BD48EBFDBEB46CAC773E012B44821B739AB21C36C",
        "69E31AAA693FC640479AE4FF51F8305DAF52E5F310314F689BBCE049FE3B6DDC", "A361D22FFE3A92C560CACF3EEBCF6C79BEBF6F4FFCEF7F1BB6FF489FB257435B",
        "E797F8858368B7544A6A5DEF80D27D60C11908632F5D8947D5AB7DEE6F2A0D72", "0CCB9F4BCFC273FCC83207D2898CB3A8A1B6557BB8E38BD205B162DA64E2B263",
        "3406C8D8861FB62662F8F9E926A3B07C2CBB14A211A25C23C7101DB200E7E5E2", "3F06193AD0C771DF6E953CBBE3C3AA005C3EC2EB7C381985CF04E4AE7436EDF9",
        "9572FF47F34F083B03DE1546914982492BA52A5606A998F21C5F375F83295B12", "9705E5C6B24E990A0D28EC8C9DE13630E5214A4E55DCA8FBA4698064B44AD25F",
        "4D8E1E74E71C25F92BF4105F49DB7DD8675329FF8BCCB9B99D444A18FF436D42" };

    public static readonly bool Pt = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "pt";
    public static string T(string p, string e) { return Pt ? p : e; }

    public string Pasta, Steam, Dados;
    public bool SemSaves, OutrosMods;
    public Action<string> Diz = delegate { };
    readonly Dictionary<string, byte[]> itens = new Dictionary<string, byte[]>();

    public Mod(string pasta, string steam, string dados)
    {
        Steam = steam ?? AchaSteam();
        Pasta = pasta ?? AchaJogo(Steam);
        Dados = dados ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "MKXTag");
    }

    string P(string nome) { return Path.Combine(Pasta, nome); }
    public bool Instalado { get { return Pasta != null && File.Exists(P("MKXTag.asi")); } }

    static string Hex(byte[] h) { return BitConverter.ToString(h).Replace("-", ""); }
    static string Sha(byte[] b) { using (var s = SHA256.Create()) return Hex(s.ComputeHash(b)); }
    static string Sha(string p)
    {
        using (var s = SHA256.Create())
        using (var f = new FileStream(p, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) return Hex(s.ComputeHash(f));
    }

    // ---- achar o jogo (so leitura)
    static string AchaSteam()
    {
        foreach (var p in new[] { Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam", "SteamPath", null) as string,
                                  Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath", null) as string })
            if (!string.IsNullOrEmpty(p) && Directory.Exists(p)) return p.Replace('/', '\\');
        return @"C:\Program Files (x86)\Steam";
    }
    static string AchaJogo(string steam)
    {
        var libs = new List<string> { steam }; var vdf = Path.Combine(steam, @"steamapps\libraryfolders.vdf");
        if (File.Exists(vdf)) foreach (Match m in Regex.Matches(File.ReadAllText(vdf), "\"path\"\\s+\"([^\"]+)\"")) libs.Add(m.Groups[1].Value.Replace(@"\\", @"\"));
        foreach (var l in libs.Distinct(StringComparer.OrdinalIgnoreCase))
        {
            var dir = "MK10"; var acf = Path.Combine(l, @"steamapps\appmanifest_307780.acf");
            if (File.Exists(acf)) { var m = Regex.Match(File.ReadAllText(acf), "\"installdir\"\\s+\"([^\"]+)\""); if (m.Success) dir = m.Groups[1].Value; }
            var p = Path.Combine(l, "steamapps", "common", dir, "Binaries", "Retail");
            if (File.Exists(Path.Combine(p, "MK10.exe"))) return p;
        }
        return null;
    }

    // ---- conferencias
    void ConfereJogo()
    {
        if (Pasta == null) throw new Aviso(T("Mortal Kombat XL não encontrado nas bibliotecas da Steam. Escolha a pasta do MK10.exe.", "Mortal Kombat XL was not found in your Steam libraries. Choose the MK10.exe folder."));
        if (!File.Exists(P("MK10.exe"))) throw new Aviso(T("MK10.exe não está em ", "MK10.exe is not in ") + Pasta);
        Pasta = Path.GetFullPath(Pasta);
        if (new[] { "MK10", "MK10Game", "MKXLauncher" }.Any(n => Process.GetProcessesByName(n).Length > 0)) throw new Aviso(T("O jogo está aberto. Feche-o e tente de novo.", "The game is running. Close it and try again."));
    }
    // Falha antes de mudar qualquer coisa se a pasta ou um arquivo do mod nao puder ser gravado
    void ConfereEscrita()
    {
        var t = P("MKXTag_teste.tmp"); File.WriteAllText(t, ""); File.Delete(t);
        foreach (var n in DoMod.Concat(new[] { "dinput8.dll" }).Where(n => File.Exists(P(n))))
            try { File.Open(P(n), FileMode.Open, FileAccess.ReadWrite, FileShare.None).Close(); }
            catch (Exception) { throw new Aviso(n + T(" está em uso ou protegido contra gravação. Nada foi alterado.", " is in use or write-protected. Nothing was changed.")); }
    }
    // Os arquivos do mod ficam na pasta mod, ao lado do instalador. So entram se forem exatamente os desta versao
    void AbrePacote()
    {
        var pasta = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "mod");
        if (!Directory.Exists(pasta)) throw new Aviso(T("A pasta mod não está ao lado do instalador. Extraia o ZIP inteiro e abra de novo.", "The mod folder is not next to the installer. Extract the whole ZIP and open it again."));
        foreach (var n in Pacote)
        {
            var f = Path.Combine(pasta, n); if (!File.Exists(f)) throw new Aviso(T("Falta ", "Missing file: ") + n + T(" na pasta mod. O antivírus pode ter removido.", " in the mod folder. Your antivirus may have removed it."));
            itens[n] = File.ReadAllBytes(f);
            if (Sha(itens[n]) != Hashes[n]) throw new Aviso(n + T(" está diferente do original. Baixe de novo.", " differs from the original. Download it again."));
        }
    }
    enum Carregador { Nenhum, Nosso, Outro }
    Carregador QualCarregador() { var d = P("dinput8.dll"); return !File.Exists(d) ? Carregador.Nenhum : Sha(d) == DllHash ? Carregador.Nosso : Carregador.Outro; }
    List<string> OutrosAsi()
    {
        return new[] { "", "scripts", "plugins", "update" }.Select(P).Where(Directory.Exists).SelectMany(d => Directory.GetFiles(d, "*.asi"))
            .Where(f => !f.Equals(P("MKXTag.asi"), StringComparison.OrdinalIgnoreCase)).Select(Path.GetFileName).ToList();
    }
    List<string> Saves()
    {
        var u = Path.Combine(Steam, "userdata");
        return Directory.Exists(u) ? Directory.GetDirectories(u).Select(d => Path.Combine(d, "307780")).Where(Directory.Exists).ToList() : new List<string>();
    }

    // Confere tudo sem mudar nada
    public void Confere()
    {
        ConfereJogo(); Diz(T("Jogo encontrado", "Game found"));
        if (Sha(P("MK10.exe")) != ExeHash) throw new Aviso(T("Esta versão do MK10.exe não é a compatível (Steam, build 5780873). O mod não foi instalado.", "This MK10.exe is not the supported version (Steam, build 5780873). The mod was not installed."));
        AbrePacote(); Diz(T("Versão compatível", "Supported version"));
        if (QualCarregador() == Carregador.Outro) throw new Aviso(T("Já existe outro dinput8.dll na pasta do jogo (outro mod). Nada foi sobrescrito.", "Another dinput8.dll already exists in the game folder (another mod). Nothing was overwritten."));
        var outros = OutrosAsi().Concat(Proxies.Where(n => File.Exists(P(n)))).ToList(); var nomes = string.Join(", ", outros);
        if (outros.Any(n => n.IndexOf("MKXHook", StringComparison.OrdinalIgnoreCase) >= 0)) throw new Aviso(T("MKXHook encontrado. Ele altera o mesmo ponto do jogo e não pode ser usado junto.", "MKXHook found. It changes the same spot of the game and cannot be used together."));
        if (outros.Count > 0 && !OutrosMods) throw new Pergunta("mods", T("Há outros mods na pasta do jogo: ", "There are other mods in the game folder: ") + nomes + T(". O MKX TAG não foi testado com eles.", ". MKX TAG was not tested with them."));
        Diz(outros.Count > 0 ? T("Outros mods aceitos: ", "Other mods accepted: ") + nomes : T("Nenhum conflito com outros mods", "No conflicts with other mods"));
        if (!SemSaves && Saves().Count == 0) throw new Pergunta("saves", T("Não achei seus saves para fazer uma cópia. O mod não mexe neles.", "Your saves were not found, so they cannot be backed up. The mod does not touch them."));
    }

    // ---- copias
    string NovaPasta(string tipo) { var d = Path.Combine(Dados, tipo, DateTime.Now.ToString("yyyy-MM-dd_HH-mm-ss-fff", CultureInfo.InvariantCulture)); Directory.CreateDirectory(d); return d; }
    static void CopiaPasta(string de, string para)
    {
        Directory.CreateDirectory(para);
        foreach (var f in Directory.GetFiles(de)) File.Copy(f, Path.Combine(para, Path.GetFileName(f)));
        foreach (var d in Directory.GetDirectories(de)) CopiaPasta(d, Path.Combine(para, Path.GetFileName(d)));
    }
    // Guarda os arquivos do mod que estao na pasta do jogo. Devolve a pasta da copia, ou nada se nao havia mod
    string Guarda()
    {
        var ha = DoMod.Where(n => File.Exists(P(n))).ToList(); if (ha.Count == 0) return null;
        if (QualCarregador() == Carregador.Nosso) ha.Add("dinput8.dll");
        var para = NovaPasta("versoes");
        foreach (var n in ha)
        {
            File.Copy(P(n), Path.Combine(para, n));
            if (Sha(Path.Combine(para, n)) != Sha(P(n))) throw new Aviso(T("A cópia de segurança não confere. Nada foi alterado: ", "The backup does not match. Nothing was changed: ") + n);
        }
        return para;
    }
    // Apaga da pasta do jogo so o que e do mod. O carregador fica se outro mod precisar dele
    void Apaga()
    {
        if (QualCarregador() == Carregador.Nosso && OutrosAsi().Count == 0) File.Delete(P("dinput8.dll"));      // primeiro: sem ele o mod nao carrega
        foreach (var n in DoMod) File.Delete(P(n));
    }
    void Devolve(string de)
    {
        Apaga();
        foreach (var n in DoMod.Where(n => File.Exists(Path.Combine(de, n)))) File.Copy(Path.Combine(de, n), P(n), true);
        if (File.Exists(Path.Combine(de, "dinput8.dll")) && QualCarregador() == Carregador.Nenhum) File.Copy(Path.Combine(de, "dinput8.dll"), P("dinput8.dll"));
    }
    // INI novo com os valores que o usuario tinha mudado no antigo. Chaves que nao existem mais sao ignoradas
    static string[] JuntaIni(string[] antigo, string[] novo, List<string> mantidas)
    {
        var val = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase); var golpes = new List<string>(); var sec = "";
        foreach (var l in antigo)
        {
            Match m = Regex.Match(l, @"^\s*\[(.+)\]"); if (m.Success) { sec = m.Groups[1].Value; continue; }
            m = Regex.Match(l, @"^\s*(\w+)\s*=\s*(.*?)\s*$"); if (!m.Success) continue;
            if (sec == "MKXTag") val[m.Groups[1].Value] = m.Groups[2].Value; else if (sec == "AssistMoves") { golpes.Add(l); mantidas.Add(m.Groups[1].Value); }
        }
        var fim = new List<string>(); sec = "";
        foreach (var l in novo)
        {
            Match m = Regex.Match(l, @"^\s*\[(.+)\]"); if (m.Success) sec = m.Groups[1].Value;
            m = Regex.Match(l, @"^(\w+)=(.*)$"); string v;
            if (sec == "MKXTag" && m.Success && val.TryGetValue(m.Groups[1].Value, out v) && v != m.Groups[2].Value) { mantidas.Add(m.Groups[1].Value); fim.Add(m.Groups[1].Value + "=" + v); } else fim.Add(l);
        }
        return fim.Concat(golpes).ToArray();
    }
    static string[] Linhas(byte[] b) { var l = new List<string>(); using (var r = new StreamReader(new MemoryStream(b))) for (string s; (s = r.ReadLine()) != null;) l.Add(s); return l.ToArray(); }

    // ---- acoes
    public void Instala()
    {
        Confere(); ConfereEscrita();
        if (!SemSaves) { var bk = NovaPasta("saves"); foreach (var s in Saves()) CopiaPasta(s, Path.Combine(bk, Path.GetFileName(Path.GetDirectoryName(s)), "307780")); Diz(T("Saves copiados para Documentos\\MKXTag", "Saves backed up to Documents\\MKXTag")); }
        bool atualiza = Instalado; var volta = Guarda(); if (volta != null) Diz(T("Versão anterior guardada", "Previous version stored"));
        try
        {
            // o carregador vai por ultimo, porque sem ele o mod nao carrega
            File.WriteAllBytes(P("MKXTag.asi"), itens["MKXTag.asi"]);
#if TESTE
            throw new Aviso("falha provocada");
#pragma warning disable 162
#endif
            var ini = P("MKXTag.ini"); var mantidas = new List<string>();
            if (File.Exists(ini) && Sha(ini) != Hashes["MKXTag.ini"] && !IniOriginais.Contains(Sha(ini)))
            {
                File.WriteAllLines(ini, JuntaIni(File.ReadAllLines(ini), Linhas(itens["MKXTag.ini"]), mantidas), new UTF8Encoding(false));
                if (mantidas.Count > 0) Diz(T("Seus ajustes foram mantidos", "Your settings were kept"));
            }
            else File.WriteAllBytes(ini, itens["MKXTag.ini"]);
            if (QualCarregador() == Carregador.Nenhum) File.WriteAllBytes(P("dinput8.dll"), itens["dinput8.dll"]);
            foreach (var n in new[] { "MKXTag.asi", "dinput8.dll" })
                if (!File.Exists(P(n)) || Sha(P(n)) != Hashes[n]) throw new Aviso(n + T(" não ficou na pasta do jogo. O antivírus pode ter bloqueado.", " did not stay in the game folder. Your antivirus may have blocked it."));
            if (Sha(P("MK10.exe")) != ExeHash) throw new Aviso(T("O MK10.exe mudou durante a instalação.", "MK10.exe changed during the installation."));
        }
        catch (Exception e)
        {
            try { if (volta != null) Devolve(volta); else Apaga(); }
            catch (Exception f) { throw new Aviso(e.Message + " " + T("Não foi possível desfazer: ", "Could not undo: ") + f.Message); }
            throw new Aviso(e.Message + " " + T("A pasta do jogo voltou ao que era antes.", "The game folder is back to its previous state."));
        }
        Diz(atualiza ? T("Atualizado para a ", "Updated to ") + Versao : T("Arquivos do mod copiados e conferidos", "Mod files copied and checked"));
    }
    public void Remove()
    {
        ConfereJogo(); ConfereEscrita(); var tinha = Guarda(); var antes = QualCarregador(); Apaga();
        Diz(tinha != null ? T("Log e ajustes guardados em Documentos\\MKXTag", "Log and settings kept in Documents\\MKXTag") : T("O mod não estava instalado", "The mod was not installed"));
        if (antes == Carregador.Outro) Diz(T("dinput8.dll mantido: é de outro mod", "dinput8.dll kept: it belongs to another mod"));
        else if (QualCarregador() == Carregador.Nosso) Diz(T("dinput8.dll mantido: outro mod usa esse carregador", "dinput8.dll kept: another mod uses this loader"));
        Diz(T("Nenhum arquivo do jogo foi alterado", "No game file was changed"));
    }
    // Copia guardada mais recente com um MKXTag.asi diferente do instalado
    public string Anterior()
    {
        var d = Path.Combine(Dados, "versoes"); if (Pasta == null || !Directory.Exists(d)) return null; var agora = Instalado ? Sha(P("MKXTag.asi")) : "";
        return Directory.GetDirectories(d).OrderByDescending(Path.GetFileName, StringComparer.Ordinal).FirstOrDefault(x => File.Exists(Path.Combine(x, "MKXTag.asi")) && Sha(Path.Combine(x, "MKXTag.asi")) != agora);
    }
    public void Restaura()
    {
        ConfereJogo(); var de = Anterior(); if (de == null) throw new Aviso(T("Não há versão anterior guardada.", "There is no previous version stored."));
        if (QualCarregador() == Carregador.Outro) throw new Aviso(T("Há outro dinput8.dll na pasta do jogo. Nada foi alterado.", "There is another dinput8.dll in the game folder. Nothing was changed."));
        ConfereEscrita(); var atual = Guarda();
        try { Devolve(de); if (Sha(P("MKXTag.asi")) != Sha(Path.Combine(de, "MKXTag.asi"))) throw new Aviso(T("Cópia incompleta.", "Incomplete copy.")); }
        catch (Exception) { if (atual != null) Devolve(atual); else Apaga(); throw; }
        Diz(T("Versão de ", "Version from ") + Path.GetFileName(de).Substring(0, 10) + T(" de volta", " is back"));
    }
}

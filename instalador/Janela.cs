// Janela do instalador e modo por linha de comando.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows.Forms;

[assembly: AssemblyTitle("MKX TAG Setup")]
[assembly: AssemblyDescription("Installer for MKX TAG, an offline fan mod for Mortal Kombat XL")]
[assembly: AssemblyProduct("MKX TAG")]
[assembly: AssemblyCompany("MKX TAG contributors")]
[assembly: AssemblyCopyright("MIT License. Unofficial fan project.")]
[assembly: AssemblyVersion("1.0.0.0")]
[assembly: AssemblyFileVersion("1.0.0.0")]
[assembly: AssemblyInformationalVersion("1.0.0 RC1")]

class Janela : Form
{
    static readonly Color Branco = Color.FromArgb(242, 240, 237), Cinza = Color.FromArgb(169, 169, 169), Vermelho = Color.FromArgb(169, 39, 41), Escuro = Color.FromArgb(24, 24, 24);
    readonly float k; readonly Mod mod; readonly Image fundo;
    readonly Button instalar, remover, anterior, pasta; readonly List<string> linhas = new List<string>();
    string titulo, detalhe; bool erro, ocupado;

    static string T(string p, string e) { return Mod.T(p, e); }
    int U(float v) { return (int)Math.Round(v * k); }
    Font F(float px, FontStyle s = FontStyle.Regular) { return new Font("Segoe UI", px * k, s, GraphicsUnit.Pixel); }

    [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int a, ref int v, int n);
    protected override void OnHandleCreated(EventArgs e) { base.OnHandleCreated(e); int v = 1; try { DwmSetWindowAttribute(Handle, 20, ref v, 4); } catch (Exception) { } }   // barra de titulo escura

    public Janela(Mod m)
    {
        mod = m; using (var g = CreateGraphics()) k = g.DpiX / 96f;
        fundo = Image.FromStream(Assembly.GetExecutingAssembly().GetManifestResourceStream("fundo.jpg"));
        Icon = new Icon(Assembly.GetExecutingAssembly().GetManifestResourceStream("icone.ico"), 32, 32);
        Text = "MKX TAG " + Mod.Versao; AutoScaleMode = AutoScaleMode.None; ClientSize = new Size(U(860), U(520)); BackColor = Color.Black; DoubleBuffered = true;
        FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen;
        instalar = Botao(40, 440, 190, true, () => Roda(mod.Instala, T("INSTALADO", "INSTALLED"), T("Abra o jogo com a Steam offline e escolha Luta em Duplas.", "Start the game with Steam offline and pick Tag Team.")));
        anterior = Botao(242, 440, 150, false, () => Roda(mod.Restaura, T("VERSÃO ANTERIOR DE VOLTA", "PREVIOUS VERSION RESTORED"), "")); anterior.Text = T("Versão anterior", "Previous version");
        remover = Botao(404, 440, 120, false, () => { if (Confirma(T("Remover o MKX TAG? Seus ajustes ficam guardados em Documentos\\MKXTag.", "Remove MKX TAG? Your settings are kept in Documents\\MKXTag."))) Roda(mod.Remove, T("REMOVIDO", "REMOVED"), T("O jogo está como antes.", "The game is back to how it was.")); }); remover.Text = T("Remover", "Remove");
        pasta = Botao(698, 440, 122, false, EscolhePasta); pasta.Text = T("Pasta do jogo", "Game folder");
        AcceptButton = instalar; Atualiza();
        titulo = mod.Pasta == null ? T("JOGO NÃO ENCONTRADO", "GAME NOT FOUND") : mod.Instalado ? T("O MOD JÁ ESTÁ INSTALADO", "THE MOD IS INSTALLED") : T("PRONTO PARA INSTALAR", "READY TO INSTALL");
        detalhe = mod.Pasta == null ? T("Clique em Pasta do jogo e escolha onde está o MK10.exe.", "Click Game folder and choose where MK10.exe is.") : mod.Pasta; erro = mod.Pasta == null;
    }
    Button Botao(int x, int y, int w, bool forte, Action a)
    {
        var b = new Button { Location = new Point(U(x), U(y)), Size = new Size(U(w), U(42)), FlatStyle = FlatStyle.Flat, ForeColor = Branco, BackColor = forte ? Vermelho : Escuro, Font = F(15, forte ? FontStyle.Bold : FontStyle.Regular), Cursor = Cursors.Hand };
        b.FlatAppearance.BorderColor = forte ? Vermelho : Color.FromArgb(70, 70, 70); b.FlatAppearance.MouseOverBackColor = forte ? Color.FromArgb(196, 50, 52) : Color.FromArgb(44, 44, 44); b.FlatAppearance.MouseDownBackColor = Color.Black;
        b.GotFocus += delegate { b.FlatAppearance.BorderColor = Branco; }; b.LostFocus += delegate { b.FlatAppearance.BorderColor = forte ? Vermelho : Color.FromArgb(70, 70, 70); };
        b.Click += delegate { a(); }; Controls.Add(b); return b;
    }
    void Atualiza()
    {
        bool tem = mod.Pasta != null; instalar.Text = mod.Instalado ? T("ATUALIZAR", "UPDATE") : T("INSTALAR", "INSTALL");
        instalar.Enabled = tem && !ocupado; instalar.BackColor = instalar.Enabled ? Vermelho : Escuro; instalar.FlatAppearance.BorderColor = instalar.BackColor; pasta.Enabled = !ocupado; remover.Visible = mod.Instalado; remover.Enabled = !ocupado; anterior.Enabled = !ocupado;
        try { anterior.Visible = mod.Anterior() != null; } catch (Exception) { anterior.Visible = false; }
        remover.Left = anterior.Visible ? U(404) : U(242); Invalidate();
    }
    bool Confirma(string t) { return MessageBox.Show(this, t, "MKX TAG", MessageBoxButtons.YesNo, MessageBoxIcon.Question, MessageBoxDefaultButton.Button2) == DialogResult.Yes; }
    void EscolhePasta()
    {
        using (var d = new OpenFileDialog { Filter = "MK10.exe|MK10.exe", Title = T("Escolha o MK10.exe", "Choose MK10.exe"), InitialDirectory = mod.Pasta ?? "" })
            if (d.ShowDialog(this) == DialogResult.OK) { mod.Pasta = Path.GetDirectoryName(d.FileName); linhas.Clear(); erro = false; titulo = mod.Instalado ? T("O MOD JÁ ESTÁ INSTALADO", "THE MOD IS INSTALLED") : T("PRONTO PARA INSTALAR", "READY TO INSTALL"); detalhe = mod.Pasta; Atualiza(); }
    }
    async void Roda(Action acao, string pronto, string dica)
    {
        while (true)
        {
            ocupado = true; erro = false; linhas.Clear(); titulo = T("TRABALHANDO...", "WORKING..."); detalhe = ""; Atualiza();
            mod.Diz = s => BeginInvoke((Action)(() => { linhas.Add(s); Invalidate(); }));
            Exception x = null; try { await Task.Run(acao); } catch (Exception e) { x = e; }
            ocupado = false; var q = x as Pergunta;
            if (q != null && Confirma(q.Message + T("\n\nContinuar mesmo assim?", "\n\nContinue anyway?"))) { if (q.Tipo == "mods") mod.OutrosMods = true; else mod.SemSaves = true; continue; }
            erro = x != null; titulo = erro ? T("NADA FOI INSTALADO", "NOTHING WAS INSTALLED") : pronto; detalhe = erro ? Texto(x) : dica;
            if (erro && acao != (Action)mod.Instala) titulo = T("NÃO DEU CERTO", "SOMETHING WENT WRONG");
            Atualiza(); return;
        }
    }
    public static string Texto(Exception x) { return x is UnauthorizedAccessException ? T("Sem permissão para gravar na pasta do jogo. Abra o instalador como administrador.", "No permission to write to the game folder. Run the installer as administrator.") : x.Message; }

    protected override void OnPaint(PaintEventArgs e)
    {
        var g = e.Graphics; g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.DrawImage(fundo, 0, 0, ClientSize.Width, ClientSize.Height);
        const TextFormatFlags quebra = TextFormatFlags.WordBreak | TextFormatFlags.NoPrefix;
        using (var f = F(12, FontStyle.Bold)) { TextRenderer.DrawText(g, "MKX TAG " + Mod.Versao, f, new Point(U(38), U(18)), Cinza); TextRenderer.DrawText(g, T("MOD DE FÃS NÃO OFICIAL", "UNOFFICIAL FAN MOD"), f, new Rectangle(U(500), U(18), U(322), U(20)), Cinza, TextFormatFlags.Right); }
        using (var f = F(19, FontStyle.Bold)) TextRenderer.DrawText(g, titulo, f, new Point(U(36), U(212)), erro ? Color.FromArgb(232, 92, 92) : Branco);
        using (var f = F(14)) TextRenderer.DrawText(g, detalhe, f, new Rectangle(U(37), U(243), U(430), U(82)), Cinza, detalhe == mod.Pasta ? TextFormatFlags.PathEllipsis | TextFormatFlags.NoPrefix : quebra);
        float y = erro ? 330 : detalhe.Length == 0 ? 246 : 292;
        using (var f = F(14)) using (var p = new Pen(Vermelho, 2 * k)) foreach (var l in erro ? new string[0] : linhas.ToArray())
        {
            g.SmoothingMode = SmoothingMode.AntiAlias; g.DrawLines(p, new[] { new PointF(42 * k, (y + 10) * k), new PointF(46 * k, (y + 14) * k), new PointF(54 * k, (y + 5) * k) });
            TextRenderer.DrawText(g, l, f, new Point(U(60), U(y)), Branco); y += 22;
        }
        using (var f = F(12)) TextRenderer.DrawText(g, T("Só para jogo local e offline. Nenhum arquivo do jogo é alterado.", "Local and offline play only. No game file is changed."), f, new Point(U(37), U(492)), Cinza);
    }

    // MKX-TAG-Setup.exe [/install | /update | /remove | /restore | /check] [/game=pasta] [/nosaves] [/allowmods] [/steam=pasta] [/data=pasta]
    [STAThread]
    static int Main(string[] a)
    {
        Func<string, string> v = n => a.Where(x => x.StartsWith("/" + n + "=", StringComparison.OrdinalIgnoreCase)).Select(x => x.Substring(n.Length + 2)).FirstOrDefault();
        Func<string, bool> tem = n => a.Contains("/" + n, StringComparer.OrdinalIgnoreCase);
        Mod m; try { m = new Mod(v("game"), v("steam"), v("data")); } catch (Exception x) { MessageBox.Show(x.Message, "MKX TAG"); return 1; }
        m.SemSaves = tem("nosaves"); m.OutrosMods = tem("allowmods");
        Action acao = tem("install") || tem("update") ? m.Instala : tem("remove") ? m.Remove : tem("restore") ? m.Restaura : tem("check") ? (Action)m.Confere : null;
        if (acao != null)
        {
            m.Diz = Console.WriteLine;
            try { acao(); Console.WriteLine("OK"); return 0; } catch (Exception x) { Console.WriteLine(T("CANCELADO: ", "CANCELLED: ") + Texto(x)); return 1; }
        }
        Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false); Application.Run(new Janela(m)); return 0;
    }
}

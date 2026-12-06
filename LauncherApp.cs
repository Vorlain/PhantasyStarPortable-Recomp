using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Threading.Tasks;
using Microsoft.Win32;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Windows.Media.Effects;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;

namespace PhantasyStarLauncher {
    public class App : Application {
        [STAThread]
        public static void Main() {
            var app = new App();
            app.Run(new MainWindow());
        }
    }

    public class MainWindow : Window {
        string BaseDir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
        string ArtDir  = System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), "launcher_art");
        string CfgPath = System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), "launcher_config.json");

        int selectedGame = 0;
        bool muted = false;
        double themeVol = 0.20;
        MediaPlayer media = new MediaPlayer();

        Canvas starCanvas = new Canvas();
        List<Tuple<Ellipse, double, double>> stars = new List<Tuple<Ellipse, double, double>>();
        Random rng = new Random();

        LinearGradientBrush bgGrad;
        TextBlock hdrTitle, hdrSub, statusTxt;
        Button btnMute, btnFull;
        Slider volSlider;

        Grid viewSelect, viewGame;
        TranslateTransform gameSlide = new TranslateTransform(48, 0);
        Button[] tabBtns = new Button[5];
        Grid[] subPages = new Grid[5];

        Image heroImg;
        TextBlock heroTitle, heroDesc, lblBldTitle, lblChkIso, lblChkElf, lblCompatInfo;
        Button btnPlayNow;
        ComboBox cbRend, cbRes, cbFps, cbInterp, cbMVol, cbBgmVol, cbSfxVol, cbRs, cbDz, cbOnMode;
        CheckBox chkVsync, chkShowFps, chkGpuVtx, chkGeThr, chkConsole, chkAudio, chkInvY, chkRev;
        TextBox tbMenuKey, tbCross, tbCircle, tbSquare, tbTriangle, tbL, tbR, tbStart, tbSelect;
        TextBox tbIp, tbPort, tbNick, tbBldIso, tbBldEb, tbBldLog;
        ListBox lstMods;

        Dictionary<string, string> cfg = new Dictionary<string, string> {
            {"psp1_iso", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), "Phantasy Star Portable (USA).iso")},
            {"psp1_eboot", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), @"psp1_us_extracted\ULUS10410_BOOT.BIN")},
            {"psp1_exe", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), @"PSP1_Recomp\port\build\Release\psp1.exe")},
            {"psp1_dir", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), "PSP1_Recomp")},
            {"psp2_iso", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), "2340 - Phantasy Star Portable 2 (USA).iso")},
            {"psp2_eboot", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), @"psp2_us_extracted\ULUS10529_EBOOT.BIN")},
            {"psp2_exe", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), @"PSP2I_Recomp\port\build\Release\psp2i.exe")},
            {"psp2_dir", System.IO.Path.Combine(AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\'), "PSP2I_Recomp")},
            {"renderer","opengl"}, {"resolution","1080p"}, {"fps","30"}, {"interp","60 from 30"},
            {"vsync","True"}, {"show_fps","False"}, {"gpu_vertex","True"}, {"ge_thread","True"}, {"show_console","False"},
            {"enable_audio","True"}, {"master_vol","100"}, {"music_vol","85"}, {"sfx_vol","100"},
            {"rs_speed","1.2"}, {"deadzone","20"}, {"invert_y","False"}, {"menu_key","F1"},
            {"bind_cross","K"}, {"bind_circle","L"}, {"bind_square","J"}, {"bind_triangle","I"},
            {"bind_l","Q"}, {"bind_r","E"}, {"bind_start","Enter"}, {"bind_select","Backspace"},
            {"online_mode","Offline / Single-Player"}, {"online_ip",""}, {"online_port","27321"},
            {"online_nick","Guardian"}, {"revised_lobby","False"}
        };

        Brush Hex(string h) { return (SolidColorBrush)new BrushConverter().ConvertFrom(h); }
        BitmapImage LoadBmp(string file) {
            string p = System.IO.Path.Combine(ArtDir, file);
            if (!File.Exists(p)) return null;
            var b = new BitmapImage(); b.BeginInit(); b.UriSource = new Uri(p); b.CacheOption = BitmapCacheOption.OnLoad; b.EndInit(); return b;
        }
        void PlayTheme(int g) { media.Stop(); if (muted || g == 0) return; string w = System.IO.Path.Combine(ArtDir, g == 1 ? "psp1_theme.wav" : "psp2_theme.wav"); if (File.Exists(w)) { media.Open(new Uri(w)); media.Volume = themeVol; media.Play(); } }
        Button MakeBtn(string txt, string borderHex, double w = 0, double h = 34) {
            var b = new Button { Content = txt, Foreground = Hex("#F2F6FF"), Background = Hex("#1C253C"), BorderBrush = Hex(borderHex), BorderThickness = new Thickness(1.5), FontSize = 13, FontWeight = FontWeights.SemiBold, Height = h, Cursor = Cursors.Hand, Padding = new Thickness(12, 4, 12, 4) };
            if (w > 0) b.Width = w; return b;
        }
        public MainWindow() {
            Title = "Phantasy Star Portable - PC Recompilation Launcher"; Width = 1280; Height = 780; MinWidth = 1040; MinHeight = 680;
            WindowStartupLocation = WindowStartupLocation.CenterScreen; WindowStyle = WindowStyle.None; ResizeMode = ResizeMode.CanResize; ShowInTaskbar = true; Background = Hex("#0A0E18");
            string icoPath = System.IO.Path.Combine(ArtDir, "launcher.ico"); if (File.Exists(icoPath)) Icon = new BitmapImage(new Uri(icoPath));
            var rootBorder = new Border { BorderBrush = Hex("#2A3A5E"), BorderThickness = new Thickness(1.5) };
            bgGrad = new LinearGradientBrush(Col("#0E1930"), Col("#070A12"), 90);
            var rootGrid = new Grid { Background = bgGrad, ClipToBounds = true }; rootBorder.Child = rootGrid; Content = rootBorder;
            starCanvas.IsHitTestVisible = false; rootGrid.Children.Add(starCanvas);
            for (int i = 0; i < 80; i++) {
                double sz = (i % 6 == 0) ? 4 : 2;
                var el = new Ellipse { Width = sz, Height = sz, Fill = (i % 6 == 0) ? Brushes.DeepSkyBlue : Brushes.LightSteelBlue, Opacity = 0.25 + rng.NextDouble() * 0.65 };
                double x = rng.NextDouble() * 1920, y = rng.NextDouble() * 1080; Canvas.SetLeft(el, x); Canvas.SetTop(el, y);
                starCanvas.Children.Add(el); stars.Add(Tuple.Create(el, y, 0.25 + rng.NextDouble() * 0.85));
            }
            CompositionTarget.Rendering += (s, e) => {
                double h = ActualHeight > 0 ? ActualHeight : 780, w = ActualWidth > 0 ? ActualWidth : 1280;
                for (int i = 0; i < stars.Count; i++) { double ny = stars[i].Item2 - stars[i].Item3; if (ny < -6) { ny = h + 6; Canvas.SetLeft(stars[i].Item1, rng.NextDouble() * w); } Canvas.SetTop(stars[i].Item1, ny); stars[i] = Tuple.Create(stars[i].Item1, ny, stars[i].Item3); }
            };
            var shell = new Grid(); shell.RowDefinitions.Add(new RowDefinition { Height = new GridLength(64) }); shell.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) }); shell.RowDefinitions.Add(new RowDefinition { Height = new GridLength(26) }); rootGrid.Children.Add(shell);
            var topBar = new Border { Background = Hex("#121828"), BorderBrush = Hex("#222F4D"), BorderThickness = new Thickness(0, 0, 0, 1), Padding = new Thickness(22, 0, 14, 0) };
            topBar.MouseLeftButtonDown += (s, e) => { if (e.ButtonState == MouseButtonState.Pressed && WindowState == WindowState.Normal) DragMove(); };
            var topGrid = new Grid(); var titleStack = new StackPanel { VerticalAlignment = VerticalAlignment.Center };
            hdrTitle = new TextBlock { Text = "PHANTASY STAR PORTABLE", FontSize = 20, FontWeight = FontWeights.Bold, Foreground = Hex("#44BAFF") };
            hdrSub = new TextBlock { Text = "Click a game cover to enter its hub  |  Drag bar to move  |  F11: Fullscreen", FontSize = 11.5, Foreground = Hex("#9EB0CE") };
            titleStack.Children.Add(hdrTitle); titleStack.Children.Add(hdrSub); topGrid.Children.Add(titleStack);
            var rightControls = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Center };
            var volLabel = new TextBlock { Text = "Vol:", Foreground = Hex("#9EB0CE"), VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 6, 0) };
            volSlider = new Slider { Minimum = 0, Maximum = 100, Value = 20, Width = 100, VerticalAlignment = VerticalAlignment.Center, Margin = new Thickness(0, 0, 12, 0), Cursor = Cursors.Hand };
            volSlider.ValueChanged += (s, e) => { themeVol = volSlider.Value / 100.0; media.Volume = themeVol; };
            btnMute = MakeBtn("Theme Audio: ON", "#3ACC84", 138, 34); btnMute.Margin = new Thickness(0, 0, 8, 0);
            btnMute.Click += (s, e) => { muted = !muted; btnMute.Content = muted ? "Theme Audio: OFF" : "Theme Audio: ON"; btnMute.BorderBrush = Hex(muted ? "#64748B" : "#3ACC84"); if (muted) media.Stop(); else PlayTheme(selectedGame); };
            btnFull = MakeBtn("Fullscreen (F11)", "#44BAFF", 136, 34); btnFull.Margin = new Thickness(0, 0, 12, 0);
            Action toggleFull = () => { if (WindowState == WindowState.Maximized) { WindowState = WindowState.Normal; btnFull.Content = "Fullscreen (F11)"; } else { WindowState = WindowState.Maximized; btnFull.Content = "Windowed (F11)"; } };
            btnFull.Click += (s, e) => toggleFull(); PreviewKeyDown += (s, e) => { if (e.Key == Key.F11) toggleFull(); };
            var btnMin = MakeBtn("—", "#2A3759", 36, 34); btnMin.Margin = new Thickness(0, 0, 6, 0); btnMin.Click += (s, e) => { WindowState = WindowState.Minimized; };
            var btnClose = MakeBtn("✕", "#D9534F", 36, 34); btnClose.Click += (s, e) => { media.Stop(); Close(); };
            rightControls.Children.Add(volLabel); rightControls.Children.Add(volSlider); rightControls.Children.Add(btnMute); rightControls.Children.Add(btnFull); rightControls.Children.Add(btnMin); rightControls.Children.Add(btnClose);
            topGrid.Children.Add(rightControls); topBar.Child = topGrid; Grid.SetRow(topBar, 0); shell.Children.Add(topBar);
            var stage = new Grid { Margin = new Thickness(20, 14, 20, 10) }; Grid.SetRow(stage, 1); shell.Children.Add(stage);
            statusTxt = new TextBlock { Text = "Select a game cover to begin.", Foreground = Hex("#9EB0CE"), FontSize = 11.5, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }; Grid.SetRow(statusTxt, 2); shell.Children.Add(statusTxt);
            viewSelect = new Grid(); viewSelect.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) }); viewSelect.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(22) }); viewSelect.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) }); stage.Children.Add(viewSelect);
            Func<int, string, string, string, Border> MakeCoverCard = (gameIdx, borderHex, glowHex, imgFile) => {
                var sc = new ScaleTransform(1.0, 1.0); var gl = new DropShadowEffect { Color = Col(glowHex), BlurRadius = 20, ShadowDepth = 0, Opacity = 0.40 };
                var card = new Border { CornerRadius = new CornerRadius(10), BorderBrush = Hex(borderHex), BorderThickness = new Thickness(2), Background = Hex("#141B2C"), Cursor = Cursors.Hand, RenderTransformOrigin = new Point(0.5, 0.5), RenderTransform = sc, Effect = gl, VerticalAlignment = VerticalAlignment.Stretch, HorizontalAlignment = HorizontalAlignment.Stretch };
                var inner = new Border { CornerRadius = new CornerRadius(8), ClipToBounds = true }; var img = new Image { Source = LoadBmp(imgFile), Stretch = Stretch.UniformToFill }; RenderOptions.SetBitmapScalingMode(img, BitmapScalingMode.HighQuality); inner.Child = img; card.Child = inner;
                Action<double, double> anim = (ts, tg) => { var d = new Duration(TimeSpan.FromMilliseconds(200)); var ez = new CubicEase { EasingMode = EasingMode.EaseOut }; sc.BeginAnimation(ScaleTransform.ScaleXProperty, new DoubleAnimation(ts, d) { EasingFunction = ez }); sc.BeginAnimation(ScaleTransform.ScaleYProperty, new DoubleAnimation(ts, d) { EasingFunction = ez }); gl.BeginAnimation(DropShadowEffect.OpacityProperty, new DoubleAnimation(tg, d) { EasingFunction = ez }); };
                card.MouseEnter += (s, e) => anim(1.018, 0.90); card.MouseLeave += (s, e) => anim(1.000, 0.40); card.PreviewMouseLeftButtonDown += (s, e) => EnterHub(gameIdx);
                img.PreviewMouseLeftButtonDown += (s, e) => EnterHub(gameIdx);
                return card;
            };

            var c1 = MakeCoverCard(1, "#44BAFF", "#44BAFF", "psp1_cover.png");
            Grid.SetColumn(c1, 0); viewSelect.Children.Add(c1);
            var c2 = MakeCoverCard(2, "#FF9440", "#FF9440", "psp2_cover.png");
            Grid.SetColumn(c2, 2); viewSelect.Children.Add(c2);
            // VIEW 2: DEDICATED PER-GAME HUB
            viewGame = new Grid { Visibility = Visibility.Collapsed, Opacity = 0, RenderTransform = gameSlide };
            viewGame.RowDefinitions.Add(new RowDefinition { Height = new GridLength(46) });
            viewGame.RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
            stage.Children.Add(viewGame);

            var navBar = new Border { Background = Hex("#141B2C"), CornerRadius = new CornerRadius(8), BorderBrush = Hex("#243150"), BorderThickness = new Thickness(1), Padding = new Thickness(6) };
            var navGrid = new Grid();
            var btnBack = MakeBtn("← Game Select", "#2A3759", 136, 32); btnBack.HorizontalAlignment = HorizontalAlignment.Left;
            btnBack.Click += (s, e) => {
                selectedGame = 0; media.Stop();
                hdrTitle.Text = "PHANTASY STAR PORTABLE"; hdrTitle.Foreground = Hex("#44BAFF"); bgGrad.GradientStops[0].Color = Col("#0E1930");
                viewGame.Visibility = Visibility.Collapsed; viewSelect.Opacity = 0; viewSelect.Visibility = Visibility.Visible;
                viewSelect.BeginAnimation(OpacityProperty, new DoubleAnimation(0, 1, new Duration(TimeSpan.FromMilliseconds(220))));
            };
            navGrid.Children.Add(btnBack);

            var tabPanel = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Center };
            string[] tNames = { "Play", "Settings", "Online / LAN", "Mods", "Auto-Builder" };
            for (int i = 0; i < 5; i++) {
                int idx = i;
                tabBtns[i] = MakeBtn(tNames[i], "#2A3759", 142, 32); tabBtns[i].Margin = new Thickness(4, 0, 4, 0);
                tabBtns[i].Click += (s, e) => ShowSub(idx);
                tabPanel.Children.Add(tabBtns[i]);
            }
            navGrid.Children.Add(tabPanel); navBar.Child = navGrid;
            Grid.SetRow(navBar, 0); viewGame.Children.Add(navBar);

            var hubBox = new Border { Background = Hex("#141B2C"), CornerRadius = new CornerRadius(10), BorderBrush = Hex("#243150"), BorderThickness = new Thickness(1), Padding = new Thickness(20), Margin = new Thickness(0, 12, 0, 0) };
            var hubContent = new Grid(); hubBox.Child = hubContent;
            Grid.SetRow(hubBox, 1); viewGame.Children.Add(hubBox);
            for (int i = 0; i < 5; i++) { subPages[i] = new Grid { Visibility = i == 0 ? Visibility.Visible : Visibility.Collapsed }; hubContent.Children.Add(subPages[i]); }

            // SUB 0: PLAY
            subPages[0].ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(460) });
            subPages[0].ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(24) });
            subPages[0].ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
            var heroCard = new Border { CornerRadius = new CornerRadius(10), BorderBrush = Hex("#2E4068"), BorderThickness = new Thickness(1.5), ClipToBounds = true, Background = Hex("#0E131F") };
            heroImg = new Image { Stretch = Stretch.Uniform }; RenderOptions.SetBitmapScalingMode(heroImg, BitmapScalingMode.HighQuality);
            heroCard.Child = heroImg; Grid.SetColumn(heroCard, 0); subPages[0].Children.Add(heroCard);

            var rightPlay = new StackPanel { VerticalAlignment = VerticalAlignment.Top };
            heroTitle = new TextBlock { FontSize = 26, FontWeight = FontWeights.Bold, Foreground = Hex("#44BAFF"), TextWrapping = TextWrapping.Wrap };
            heroDesc = new TextBlock { FontSize = 13.5, Foreground = Hex("#9EB0CE"), Margin = new Thickness(0, 12, 0, 24), TextWrapping = TextWrapping.Wrap, LineHeight = 21 };
            btnPlayNow = MakeBtn("PLAY NOW", "#44BAFF", 0, 66); btnPlayNow.FontSize = 20; btnPlayNow.FontWeight = FontWeights.Bold; btnPlayNow.Margin = new Thickness(0, 0, 0, 14);
            var btnSaves = MakeBtn("Open Save Data Folder", "#2A3759", 0, 40); btnSaves.Margin = new Thickness(0, 0, 0, 10);
            btnSaves.Click += (s, e) => { string p = System.IO.Path.Combine(selectedGame == 1 ? cfg["psp1_dir"] : cfg["psp2_dir"], @"GameData\ms\PSP\SAVEDATA"); Directory.CreateDirectory(p); Process.Start("explorer.exe", p); };
            var btnLogs = MakeBtn("Open Session Logs Folder", "#2A3759", 0, 40);
            btnLogs.Click += (s, e) => { string p = System.IO.Path.Combine(selectedGame == 1 ? cfg["psp1_dir"] : cfg["psp2_dir"], @"port\build\Release\logs"); Directory.CreateDirectory(p); Process.Start("explorer.exe", p); };
            rightPlay.Children.Add(heroTitle); rightPlay.Children.Add(heroDesc); rightPlay.Children.Add(btnPlayNow); rightPlay.Children.Add(btnSaves); rightPlay.Children.Add(btnLogs);
            Grid.SetColumn(rightPlay, 2); subPages[0].Children.Add(rightPlay);
            // SUB 1: SETTINGS (Graphics, Audio, Controls & Keybinds)
            subPages[1].RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
            subPages[1].RowDefinitions.Add(new RowDefinition { Height = new GridLength(44) });
            var setCols = new Grid(); setCols.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) }); setCols.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(16) }); setCols.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
            Grid.SetRow(setCols, 0); subPages[1].Children.Add(setCols);

            Func<StackPanel, string, string[], string, double, ComboBox> AddRowCombo = (sp, lbl, opts, key, w) => {
                var g = new Grid { Margin = new Thickness(0, 3, 0, 3) };
                g.Children.Add(new TextBlock { Text = lbl, Foreground = Hex("#DCE6FA"), VerticalAlignment = VerticalAlignment.Center });
                var cb = new ComboBox { Width = w, HorizontalAlignment = HorizontalAlignment.Right };
                foreach (var o in opts) cb.Items.Add(o);
                cb.SelectedItem = cfg.ContainsKey(key) && opts.Contains(cfg[key]) ? cfg[key] : opts[0];
                g.Children.Add(cb); sp.Children.Add(g); return cb;
            };
            Func<Panel, string, string, double, CheckBox> AddChkBox = (p, txt, key, w) => {
                var c = new CheckBox { Content = txt, Foreground = Hex("#E6EEFF"), IsChecked = cfg.ContainsKey(key) && cfg[key] == "True", Width = w, Margin = new Thickness(0, 4, 0, 4) };
                p.Children.Add(c); return c;
            };
            Func<Panel, string, string, TextBox> AddKeyInput = (p, lbl, key) => {
                var dp = new DockPanel { Margin = new Thickness(0, 4, 10, 4) };
                dp.Children.Add(new TextBlock { Text = lbl, Foreground = Hex("#DCE6FA"), Width = 92, VerticalAlignment = VerticalAlignment.Center });
                var tb = new TextBox { Text = cfg.ContainsKey(key) ? cfg[key] : "", Background = Hex("#0E131F"), Foreground = Hex("#44BAFF"), BorderBrush = Hex("#324268"), TextAlignment = TextAlignment.Center, Padding = new Thickness(4) };
                tb.PreviewKeyDown += (s, e) => { e.Handled = true; tb.Text = e.Key.ToString(); };
                dp.Children.Add(tb); p.Children.Add(dp); return tb;
            };

            var leftSet = new StackPanel(); Grid.SetColumn(leftSet, 0); setCols.Children.Add(leftSet);
            var gfxBox = new Border { Background = Hex("#1B243B"), CornerRadius = new CornerRadius(8), Padding = new Thickness(14), Margin = new Thickness(0, 0, 0, 12) };
            var gfxSp = new StackPanel(); gfxBox.Child = gfxSp; leftSet.Children.Add(gfxBox);
            gfxSp.Children.Add(new TextBlock { Text = "GRAPHICS & DISPLAY", FontWeight = FontWeights.Bold, Foreground = Hex("#44BAFF"), Margin = new Thickness(0, 0, 0, 8) });
            cbRend = AddRowCombo(gfxSp, "Renderer Backend:", new[] { "opengl", "d3d11" }, "renderer", 150);
            cbRes = AddRowCombo(gfxSp, "Render Resolution:", new[] { "1080p", "720p", "480p", "auto" }, "resolution", 150);
            cbFps = AddRowCombo(gfxSp, "Game Frame Rate:", new[] { "30", "60" }, "fps", 150);
            cbInterp = AddRowCombo(gfxSp, "Frame Interpolation:", new[] { "60 from 30", "off" }, "interp", 150);
            var gfxWrap = new WrapPanel { Margin = new Thickness(0, 6, 0, 0) }; gfxSp.Children.Add(gfxWrap);
            chkVsync = AddChkBox(gfxWrap, "V-Sync", "vsync", 130); chkShowFps = AddChkBox(gfxWrap, "Show FPS", "show_fps", 130);
            chkGpuVtx = AddChkBox(gfxWrap, "GPU Vertex Transform", "gpu_vertex", 175); chkGeThr = AddChkBox(gfxWrap, "GE Render Thread", "ge_thread", 165);
            chkConsole = AddChkBox(gfxWrap, "Show Debug Console", "show_console", 180);

            var audBox = new Border { Background = Hex("#1B243B"), CornerRadius = new CornerRadius(8), Padding = new Thickness(14) };
            var audSp = new StackPanel(); audBox.Child = audSp; leftSet.Children.Add(audBox);
            audSp.Children.Add(new TextBlock { Text = "AUDIO & VOLUME", FontWeight = FontWeights.Bold, Foreground = Hex("#3ACC84"), Margin = new Thickness(0, 0, 0, 8) });
            chkAudio = AddChkBox(audSp, "Enable In-Game Audio Output", "enable_audio", 260);
            cbMVol = AddRowCombo(audSp, "Master Volume (%):", new[] { "100", "90", "80", "70", "50", "25", "0" }, "master_vol", 120);
            cbBgmVol = AddRowCombo(audSp, "Music (BGM) Vol (%):", new[] { "100", "85", "70", "50", "25", "0" }, "music_vol", 120);
            cbSfxVol = AddRowCombo(audSp, "SFX & Voice Vol (%):", new[] { "100", "85", "70", "50", "25", "0" }, "sfx_vol", 120);

            var ctrlBox = new Border { Background = Hex("#1B243B"), CornerRadius = new CornerRadius(8), Padding = new Thickness(14) };
            var ctrlSp = new StackPanel(); ctrlBox.Child = ctrlSp; Grid.SetColumn(ctrlBox, 2); setCols.Children.Add(ctrlBox);
            ctrlSp.Children.Add(new TextBlock { Text = "CONTROLS & KEYBINDS (Click box & press key)", FontWeight = FontWeights.Bold, Foreground = Hex("#FF9440"), Margin = new Thickness(0, 0, 0, 8) });
            cbRs = AddRowCombo(ctrlSp, "Right-Stick Camera Speed:", new[] { "0.75", "1.0", "1.2", "1.5", "2.0" }, "rs_speed", 130);
            cbDz = AddRowCombo(ctrlSp, "Analog Deadzone (%):", new[] { "10", "15", "20", "25", "30" }, "deadzone", 130);
            chkInvY = AddChkBox(ctrlSp, "Invert Right-Stick Y-Axis", "invert_y", 230);
            tbMenuKey = AddKeyInput(ctrlSp, "Menu Key:", "menu_key");
            var keyGrid = new System.Windows.Controls.Primitives.UniformGrid { Columns = 2, Margin = new Thickness(0, 10, 0, 0) }; ctrlSp.Children.Add(keyGrid);
            tbCross = AddKeyInput(keyGrid, "Cross (X):", "bind_cross"); tbCircle = AddKeyInput(keyGrid, "Circle (O):", "bind_circle");
            tbSquare = AddKeyInput(keyGrid, "Square ([]):", "bind_square"); tbTriangle = AddKeyInput(keyGrid, "Triangle (/):", "bind_triangle");
            tbL = AddKeyInput(keyGrid, "L Trigger:", "bind_l"); tbR = AddKeyInput(keyGrid, "R Trigger:", "bind_r");
            tbStart = AddKeyInput(keyGrid, "Start:", "bind_start"); tbSelect = AddKeyInput(keyGrid, "Select:", "bind_select");

            var btnSaveSet = MakeBtn("SAVE ALL SETTINGS", "#3ACC84", 210, 38); btnSaveSet.HorizontalAlignment = HorizontalAlignment.Left;
            var onSp = new StackPanel { MaxWidth = 520, HorizontalAlignment = HorizontalAlignment.Left };
            onSp.Children.Add(new TextBlock { Text = "AD-HOC / LAN MULTIPLAYER", FontSize = 16, FontWeight = FontWeights.Bold, Foreground = Hex("#44BAFF"), Margin = new Thickness(0, 0, 0, 14) });
            cbOnMode = AddRowCombo(onSp, "Multiplayer Mode:", new[] { "Offline / Single-Player", "Host Ad-Hoc Room", "Join Ad-Hoc Room" }, "online_mode", 250);
            Func<string, string, double, TextBox> AddOnTxt = (lbl, key, w) => {
                var g = new Grid { Margin = new Thickness(0, 5, 0, 5) };
                g.Children.Add(new TextBlock { Text = lbl, Foreground = Hex("#DCE6FA"), VerticalAlignment = VerticalAlignment.Center });
                var tb = new TextBox { Text = cfg[key], Width = w, HorizontalAlignment = HorizontalAlignment.Right, Background = Hex("#0E131F"), Foreground = Hex("#F2F6FF"), BorderBrush = Hex("#324268"), Padding = new Thickness(6, 4, 6, 4) };
                g.Children.Add(tb); onSp.Children.Add(g); return tb;
            };
            tbIp = AddOnTxt("Host / Peer IP:", "online_ip", 250); tbPort = AddOnTxt("UDP/TCP Port:", "online_port", 140); tbNick = AddOnTxt("Player Nickname:", "online_nick", 250);
            chkRev = AddChkBox(onSp, "Enable Revised Lobby Mode (PSP2 Multi-Lobby)", "revised_lobby", 360);
            var btnSaveOn = MakeBtn("Save Online Settings", "#44BAFF", 210, 38); btnSaveOn.HorizontalAlignment = HorizontalAlignment.Left; btnSaveOn.Margin = new Thickness(0, 20, 0, 0);
            onSp.Children.Add(btnSaveOn); subPages[2].Children.Add(onSp);

            subPages[3].RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
            subPages[3].RowDefinitions.Add(new RowDefinition { Height = new GridLength(46) });
            lstMods = new ListBox { Background = Hex("#0E131F"), Foreground = Hex("#F2F6FF"), BorderBrush = Hex("#2E4068") };
            Grid.SetRow(lstMods, 0); subPages[3].Children.Add(lstMods);
            var modBtns = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Bottom };
            var btnApplyMods = MakeBtn("Apply Mod Toggles", "#3ACC84", 170, 38); btnApplyMods.Margin = new Thickness(0, 0, 10, 0);
            var btnAddMod = MakeBtn("Add Mod (.wasm / .dll)...", "#44BAFF", 195, 38); btnAddMod.Margin = new Thickness(0, 0, 10, 0);
            var btnOpenMods = MakeBtn("Open Plugins Folder", "#2A3759", 175, 38);
            modBtns.Children.Add(btnApplyMods); modBtns.Children.Add(btnAddMod); modBtns.Children.Add(btnOpenMods);
            Grid.SetRow(modBtns, 1); subPages[3].Children.Add(modBtns);

            subPages[4].RowDefinitions.Add(new RowDefinition { Height = new GridLength(42) }); subPages[4].RowDefinitions.Add(new RowDefinition { Height = new GridLength(36) }); subPages[4].RowDefinitions.Add(new RowDefinition { Height = new GridLength(36) }); subPages[4].RowDefinitions.Add(new RowDefinition { Height = new GridLength(1, GridUnitType.Star) });
            var bldTop = new Grid(); lblBldTitle = new TextBlock { Text = "Auto-Builder", FontSize = 16, FontWeight = FontWeights.Bold, Foreground = Hex("#FF9440"), VerticalAlignment = VerticalAlignment.Center };
            var btnBuildNow = MakeBtn("BUILD / RECOMPILE NOW", "#FF9440", 240, 36); btnBuildNow.HorizontalAlignment = HorizontalAlignment.Right;
            bldTop.Children.Add(lblBldTitle); bldTop.Children.Add(btnBuildNow); Grid.SetRow(bldTop, 0); subPages[4].Children.Add(bldTop);
            var dpIso = new DockPanel { Margin = new Thickness(0, 4, 0, 4) }; dpIso.Children.Add(new TextBlock { Text = "ISO Image:", Foreground = Hex("#DCE6FA"), Width = 90, VerticalAlignment = VerticalAlignment.Center });
            var btnBrIso = MakeBtn("Browse...", "#2A3759", 86, 28); DockPanel.SetDock(btnBrIso, Dock.Right); btnBrIso.Margin = new Thickness(8, 0, 0, 0);
            tbBldIso = new TextBox { Background = Hex("#0E131F"), Foreground = Hex("#F2F6FF"), BorderBrush = Hex("#324268"), Padding = new Thickness(6, 3, 6, 3) }; dpIso.Children.Add(btnBrIso); dpIso.Children.Add(tbBldIso); Grid.SetRow(dpIso, 1); subPages[4].Children.Add(dpIso);
            var dpEb = new DockPanel { Visibility = Visibility.Collapsed };
            var statusCard = new Border { Background = Hex("#1B243B"), CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 6, 12, 6), Margin = new Thickness(0, 4, 0, 4) };
            var statusRow = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
            lblChkIso = new TextBlock { Text = "✔ ISO: Checking...", Foreground = Hex("#3ACC84"), FontWeight = FontWeights.SemiBold, Margin = new Thickness(0, 0, 22, 0) };
            lblChkElf = new TextBlock { Text = "✔ EBOOT/ELF: Checking...", Foreground = Hex("#3ACC84"), FontWeight = FontWeights.SemiBold, Margin = new Thickness(0, 0, 22, 0) };
            lblCompatInfo = new TextBlock { Text = "", Foreground = Hex("#44BAFF"), FontWeight = FontWeights.SemiBold };
            statusRow.Children.Add(lblChkIso); statusRow.Children.Add(lblChkElf); statusRow.Children.Add(lblCompatInfo);
            statusCard.Child = statusRow; Grid.SetRow(statusCard, 2); subPages[4].Children.Add(statusCard);
            var btnBrEb = MakeBtn("Browse...", "#2A3759", 86, 28);
            tbBldEb = new TextBox { Background = Hex("#0E131F"), Foreground = Hex("#F2F6FF"), BorderBrush = Hex("#324268"), Padding = new Thickness(6, 3, 6, 3) }; dpEb.Children.Add(btnBrEb); dpEb.Children.Add(tbBldEb); Grid.SetRow(dpEb, 2); subPages[4].Children.Add(dpEb);
            Action syncCfg = () => {
                if (selectedGame == 1) { cfg["psp1_iso"] = tbBldIso.Text; cfg["psp1_eboot"] = tbBldEb.Text; }
                else if (selectedGame == 2) { cfg["psp2_iso"] = tbBldIso.Text; cfg["psp2_eboot"] = tbBldEb.Text; }
                cfg["renderer"] = cbRend.SelectedItem.ToString(); cfg["resolution"] = cbRes.SelectedItem.ToString();
                cfg["fps"] = cbFps.SelectedItem.ToString(); cfg["interp"] = cbInterp.SelectedItem.ToString();
                cfg["vsync"] = (chkVsync.IsChecked == true).ToString(); cfg["show_fps"] = (chkShowFps.IsChecked == true).ToString();
                cfg["gpu_vertex"] = (chkGpuVtx.IsChecked == true).ToString(); cfg["ge_thread"] = (chkGeThr.IsChecked == true).ToString();
                cfg["show_console"] = (chkConsole.IsChecked == true).ToString(); cfg["enable_audio"] = (chkAudio.IsChecked == true).ToString();
                cfg["master_vol"] = cbMVol.SelectedItem.ToString(); cfg["music_vol"] = cbBgmVol.SelectedItem.ToString(); cfg["sfx_vol"] = cbSfxVol.SelectedItem.ToString();
                cfg["rs_speed"] = cbRs.SelectedItem.ToString(); cfg["deadzone"] = cbDz.SelectedItem.ToString();
                cfg["invert_y"] = (chkInvY.IsChecked == true).ToString(); cfg["menu_key"] = tbMenuKey.Text;
                cfg["bind_cross"] = tbCross.Text; cfg["bind_circle"] = tbCircle.Text; cfg["bind_square"] = tbSquare.Text; cfg["bind_triangle"] = tbTriangle.Text;
                cfg["bind_l"] = tbL.Text; cfg["bind_r"] = tbR.Text; cfg["bind_start"] = tbStart.Text; cfg["bind_select"] = tbSelect.Text;
                cfg["online_mode"] = cbOnMode.SelectedItem.ToString(); cfg["online_ip"] = tbIp.Text; cfg["online_port"] = tbPort.Text; cfg["online_nick"] = tbNick.Text;
                cfg["revised_lobby"] = (chkRev.IsChecked == true).ToString();
                foreach (var dirKey in new[] { "psp1_dir", "psp2_dir" }) {
                    string iniPath = System.IO.Path.Combine(cfg[dirKey], @"port\build\Release\psp2i_display.ini");
                    if (File.Exists(iniPath)) {
                        var lines = File.ReadAllLines(iniPath).ToList();
                        Action<string, string> setIni = (k, v) => {
                            int idx = lines.FindIndex(l => l.StartsWith(k + "="));
                            if (idx >= 0) lines[idx] = k + "=" + v; else lines.Add(k + "=" + v);
                        };
                        setIni("adhoc_address", cfg["online_ip"].Trim());
                        setIni("adhoc_port", string.IsNullOrWhiteSpace(cfg["online_port"]) ? "27321" : cfg["online_port"].Trim());
                        setIni("adhoc_name", string.IsNullOrWhiteSpace(cfg["online_nick"]) ? "GUARDIAN" : cfg["online_nick"].Trim());
                        setIni("adhoc_psn_missions", cfg["revised_lobby"] == "True" ? "on" : "off");
                        setIni("renderer", cfg["renderer"]); setIni("render_scale", cfg["resolution"]); setIni("frame_rate", cfg["fps"]);
                        setIni("master_volume", cfg["master_vol"]); setIni("music_volume", cfg["music_vol"]); setIni("sfx_volume", cfg["sfx_vol"]);
                        setIni("rs_speed", cfg["rs_speed"]); setIni("stick_deadzone", cfg["deadzone"]);
                        File.WriteAllLines(iniPath, lines);
                    }
                }
            };
            btnSaveSet.Click += (s, e) => { syncCfg(); statusTxt.Text = "All graphics, audio & keybind settings saved."; };
            btnSaveOn.Click += (s, e) => { syncCfg(); statusTxt.Text = "Online / LAN settings saved."; };
            btnOpenMods.Click += (s, e) => { string p = System.IO.Path.Combine(selectedGame == 1 ? cfg["psp1_dir"] : cfg["psp2_dir"], @"port\build\Release\plugins"); Directory.CreateDirectory(p); Process.Start("explorer.exe", p); };
            btnBrIso.Click += (s, e) => { var d = new OpenFileDialog { Filter = "PSP ISO (*.iso)|*.iso|All Files (*.*)|*.*", InitialDirectory = BaseDir }; if (d.ShowDialog() == true) { tbBldIso.Text = d.FileName; if (selectedGame == 1) cfg["psp1_iso"] = d.FileName; else cfg["psp2_iso"] = d.FileName; RefreshBuildChecks(); } };


            btnBuildNow.Click += async (s, e) => {
                AutoDetectAssets();
                bool isPsp1 = (selectedGame == 1);
                if (string.IsNullOrWhiteSpace(tbBldIso.Text)) tbBldIso.Text = isPsp1 ? cfg["psp1_iso"] : cfg["psp2_iso"];
                if (string.IsNullOrWhiteSpace(tbBldEb.Text))  tbBldEb.Text  = isPsp1 ? cfg["psp1_eboot"] : cfg["psp2_eboot"];
                syncCfg();
                btnBuildNow.IsEnabled = false;
                tbBldLog.Clear();
                string proj = isPsp1 ? cfg["psp1_dir"] : cfg["psp2_dir"];
                string isoF = tbBldIso.Text.Trim();
                string ebF  = tbBldEb.Text.Trim();
                string hooks = System.IO.Path.Combine(proj, isPsp1 ? @"port\hooks_psp1.txt" : @"port\hooks_us.txt");
                string tool = System.IO.Path.Combine(BaseDir, @"PSP2I_Recomp\psprecomp\build\tools\allegrexrecomp\Release\allegrexrecomp.exe");
                string exeN = isPsp1 ? "psp1.exe" : "psp2i.exe";

                Action<string> log = msg => Dispatcher.Invoke(() => { tbBldLog.AppendText(msg + "\r\n"); tbBldLog.ScrollToEnd(); });
                statusTxt.Text = "Building " + exeN + "...";

                await Task.Run(() => {
                    Func<string, string, int> runCmd = (cmd, args) => {
                        var p = new Process { StartInfo = new ProcessStartInfo { FileName = cmd, Arguments = args, WorkingDirectory = BaseDir, RedirectStandardOutput = true, RedirectStandardError = true, UseShellExecute = false, CreateNoWindow = true } };
                        p.OutputDataReceived += (o, ev) => { if (ev.Data != null) log(ev.Data); };
                        p.ErrorDataReceived  += (o, ev) => { if (ev.Data != null) log(ev.Data); };
                        p.Start(); p.BeginOutputReadLine(); p.BeginErrorReadLine(); p.WaitForExit();
                        return p.ExitCode;
                    };

                    if (!IsValidElf(ebF)) {
                        log("=== Step 0/4: Auto-extracting decrypted ELF from ISO ===");
                        if (!File.Exists(isoF)) { log("ERROR: ISO not found at " + isoF); return; }
                        Directory.CreateDirectory(System.IO.Path.GetDirectoryName(ebF));
                        int rc0 = runCmd("python", "\"" + System.IO.Path.Combine(BaseDir, "extract_elf.py") + "\" \"" + isoF + "\" \"" + ebF + "\"");
                        if (rc0 != 0 || !IsValidElf(ebF)) { log("ERROR: Failed to extract valid ELF from ISO."); return; }
                    } else {
                        log("=== Step 0/4: Verified auto-detected ELF (" + ebF + ") ===");
                    }

                    log("=== Step 1/4: Emitting C recompilation code ===");
                    if (runCmd(tool, "emit \"" + ebF + "\" \"" + System.IO.Path.Combine(proj, @"port\gen") + "\" recomp --hooks \"" + hooks + "\"") != 0) { log("ERROR: C emission failed."); return; }

                    log("=== Step 2/4: Configuring CMake (x64) ===");
                    if (runCmd("cmake", "-S \"" + System.IO.Path.Combine(proj, "port") + "\" -B \"" + System.IO.Path.Combine(proj, @"port\build") + "\" -A x64") != 0) { log("ERROR: CMake configure failed."); return; }

                    log("=== Step 3/4: Compiling Release executable ===");
                    if (runCmd("cmake", "--build \"" + System.IO.Path.Combine(proj, @"port\build") + "\" --config Release") != 0) { log("ERROR: Build failed."); return; }

                    string builtPsp2i = System.IO.Path.Combine(proj, @"port\build\Release\psp2i.exe");
                    string targetExe  = System.IO.Path.Combine(proj, @"port\build\Release\" + exeN);
                    if (isPsp1 && File.Exists(builtPsp2i)) File.Copy(builtPsp2i, targetExe, true);

                    log("=== BUILD COMPLETE: " + targetExe + " ===");
                });

                btnBuildNow.IsEnabled = true;
                RefreshBuildChecks(); statusTxt.Text = "Auto-Builder finished (" + exeN + ").";
            };

            btnPlayNow.Click += (s, e) => {
                AutoDetectAssets();
                if (selectedGame == 1 && !IsValidElf(cfg["psp1_eboot"]) && File.Exists(cfg["psp1_iso"])) {
                    Directory.CreateDirectory(System.IO.Path.GetDirectoryName(cfg["psp1_eboot"]));
                    Process.Start(new ProcessStartInfo { FileName = "python", Arguments = "\"" + System.IO.Path.Combine(BaseDir, "extract_elf.py") + "\" \"" + cfg["psp1_iso"] + "\" \"" + cfg["psp1_eboot"] + "\"", UseShellExecute = false, CreateNoWindow = true }).WaitForExit();
                } else if (selectedGame == 2 && !IsValidElf(cfg["psp2_eboot"]) && File.Exists(cfg["psp2_iso"])) {
                    Directory.CreateDirectory(System.IO.Path.GetDirectoryName(cfg["psp2_eboot"]));
                    Process.Start(new ProcessStartInfo { FileName = "python", Arguments = "\"" + System.IO.Path.Combine(BaseDir, "extract_elf.py") + "\" \"" + cfg["psp2_iso"] + "\" \"" + cfg["psp2_eboot"] + "\"", UseShellExecute = false, CreateNoWindow = true }).WaitForExit();
                }
                syncCfg(); media.Stop();
                string exe = selectedGame == 1 ? cfg["psp1_exe"] : cfg["psp2_exe"];
                string wd  = selectedGame == 1 ? cfg["psp1_dir"] : cfg["psp2_dir"];
                string eb  = selectedGame == 1 ? cfg["psp1_eboot"] : cfg["psp2_eboot"];
                string iso = selectedGame == 1 ? cfg["psp1_iso"] : cfg["psp2_iso"];
                if (!File.Exists(exe)) { MessageBox.Show("Executable not found:\n" + exe); return; }
                string gd = System.IO.Path.Combine(wd, "GameData"); Directory.CreateDirectory(gd);
                File.WriteAllLines(System.IO.Path.Combine(gd, "adhoc.cfg"), new[] { "mode=" + cfg["online_mode"], "ip=" + cfg["online_ip"], "port=" + cfg["online_port"], "nickname=" + cfg["online_nick"], "revised=" + cfg["revised_lobby"] });
                File.WriteAllLines(System.IO.Path.Combine(gd, "controls.cfg"), new[] { "cross=" + cfg["bind_cross"], "circle=" + cfg["bind_circle"], "square=" + cfg["bind_square"], "triangle=" + cfg["bind_triangle"], "l=" + cfg["bind_l"], "r=" + cfg["bind_r"], "start=" + cfg["bind_start"], "select=" + cfg["bind_select"], "invert_y=" + cfg["invert_y"] });
                var psi = new ProcessStartInfo {
                    FileName = exe, WorkingDirectory = wd, UseShellExecute = false,
                    Arguments = string.Format("--eboot \"{0}\" --iso \"{1}\" --renderer {2} --resolution {3} --fps {4} --rs-speed {5} --menu-key {6} --vertex-work {7} --ge-thread {8} {9} {10} {11}",
                        eb, iso, cfg["renderer"], cfg["resolution"], cfg["fps"], cfg["rs_speed"], cfg["menu_key"],
                        cfg["gpu_vertex"] == "True" ? "gpu" : "cpu", cfg["ge_thread"] == "True" ? "on" : "off",
                        cfg["show_fps"] == "True" ? "--show-fps" : "--hide-fps",
                        cfg["enable_audio"] == "True" ? "--audio" : "--no-audio",
                        cfg["show_console"] == "True" ? "--console" : "--no-console")
                };
                psi.EnvironmentVariables["PSP2I_DEADZONE"] = cfg["deadzone"];
                Process.Start(psi); Close();
            };
            tbBldLog = new TextBox { Margin = new Thickness(0, 8, 0, 0), FontFamily = new FontFamily("Consolas"), FontSize = 12, Background = Hex("#0E131F"), Foreground = Hex("#91EBAF"), BorderBrush = Hex("#324268"), IsReadOnly = true, VerticalScrollBarVisibility = ScrollBarVisibility.Auto, TextWrapping = TextWrapping.Wrap };
            Grid.SetRow(tbBldLog, 3); subPages[4].Children.Add(tbBldLog);
            Grid.SetRow(btnSaveSet, 1); subPages[1].Children.Add(btnSaveSet);
        }
        Color Col(string h) { return (Color)ColorConverter.ConvertFromString(h); }
        bool IsValidElf(string path) {
            try {
                if (string.IsNullOrWhiteSpace(path) || !File.Exists(path)) return false;
                using (var fs = File.OpenRead(path)) {
                    if (fs.Length < 4096) return false;
                    byte[] h = new byte[4];
                    fs.Read(h, 0, 4);
                    return h[0] == 0x7F && h[1] == 0x45 && h[2] == 0x4C && h[3] == 0x46;
                }
            } catch { return false; }
        }

        void AutoDetectAssets() {
            try {
                var isos = Directory.GetFiles(BaseDir, "*.iso", SearchOption.TopDirectoryOnly);
                foreach (var iso in isos) {
                    string name = System.IO.Path.GetFileName(iso);
                    if (name.IndexOf("Portable 2", StringComparison.OrdinalIgnoreCase) >= 0 || name.IndexOf("PSP2", StringComparison.OrdinalIgnoreCase) >= 0) {
                        cfg["psp2_iso"] = iso;
                    } else if (name.IndexOf("Portable", StringComparison.OrdinalIgnoreCase) >= 0 || name.IndexOf("PSP1", StringComparison.OrdinalIgnoreCase) >= 0) {
                        cfg["psp1_iso"] = iso;
                    }
                }
                string[] psp1Candidates = {
                    cfg["psp1_eboot"],
                    System.IO.Path.Combine(BaseDir, @"psp1_us_extracted\ULUS10410_BOOT.BIN"),
                    System.IO.Path.Combine(BaseDir, @"psp1_us_extracted\BOOT.BIN"),
                    System.IO.Path.Combine(BaseDir, @"psp1_us_extracted\EBOOT.BIN")
                };
                foreach (var c in psp1Candidates) { if (IsValidElf(c)) { cfg["psp1_eboot"] = c; break; } }

                string[] psp2Candidates = {
                    cfg["psp2_eboot"],
                    System.IO.Path.Combine(BaseDir, @"psp2_us_extracted\ULUS10529_EBOOT.BIN"),
                    System.IO.Path.Combine(BaseDir, @"psp2_us_extracted\ULUS10529_BOOT.BIN"),
                    System.IO.Path.Combine(BaseDir, @"psp2_us_extracted\BOOT.BIN"),
                    System.IO.Path.Combine(BaseDir, @"psp2_us_extracted\EBOOT.BIN")
                };
                foreach (var c in psp2Candidates) { if (IsValidElf(c)) { cfg["psp2_eboot"] = c; break; } }
            } catch {}
        }

        string DetectIsoSerialAndVersion(string isoPath) {
            try {
                if (string.IsNullOrWhiteSpace(isoPath) || !File.Exists(isoPath)) return "No ISO Found";
                string[] known = { "ULUS-10410", "ULES-01218", "ULJM-05309", "ULUS-10529", "ULES-01439", "NPJH-50332", "ULJM-05493" };
                using (var fs = File.OpenRead(isoPath)) {
                    byte[] buf = new byte[Math.Min(fs.Length, 1024 * 1024)];
                    int n = fs.Read(buf, 0, buf.Length);
                    string ascii = System.Text.Encoding.ASCII.GetString(buf, 0, n);
                    foreach (var s in known) {
                        if (ascii.IndexOf(s, StringComparison.OrdinalIgnoreCase) >= 0) return s;
                        string noDash = s.Replace("-", "");
                        if (ascii.IndexOf(noDash, StringComparison.OrdinalIgnoreCase) >= 0) return s;
                    }
                }
                string fn = System.IO.Path.GetFileName(isoPath);
                if (fn.IndexOf("Portable 2", StringComparison.OrdinalIgnoreCase) >= 0) return "ULUS-10529 (USA)";
                if (fn.IndexOf("Portable", StringComparison.OrdinalIgnoreCase) >= 0) return "ULUS-10410 (USA)";
                return "Unknown PSP ISO";
            } catch { return "Unreadable ISO"; }
        }

        void RefreshBuildChecks() {
            bool isPsp1 = (selectedGame == 1);
            string iso = isPsp1 ? cfg["psp1_iso"] : cfg["psp2_iso"];
            string eb  = isPsp1 ? cfg["psp1_eboot"] : cfg["psp2_eboot"];
            bool hasIso = !string.IsNullOrWhiteSpace(iso) && File.Exists(iso);
            bool hasElf = IsValidElf(eb);
            string serial = hasIso ? DetectIsoSerialAndVersion(iso) : "Missing";

            if (lblChkIso != null) {
                lblChkIso.Text = hasIso ? ("✔ ISO Found (" + serial + ")") : "✖ ISO Missing";
                lblChkIso.Foreground = Hex(hasIso ? "#3ACC84" : "#FF6B6B");
            }
            if (lblChkElf != null) {
                lblChkElf.Text = hasElf ? "✔ Decrypted EBOOT/ELF Ready" : (hasIso ? "⚡ Auto-Extracts from ISO on Build" : "✖ No EBOOT/ELF");
                lblChkElf.Foreground = Hex(hasElf ? "#3ACC84" : (hasIso ? "#FF9440" : "#FF6B6B"));
            }
            if (lblCompatInfo != null) {
                lblCompatInfo.Text = isPsp1
                    ? "Supported: ULUS-10410 (USA v1.00 ★) | ULES-01218 (EUR) | ULJM-05309 (JPN)"
                    : "Supported: ULUS-10529 (USA v1.00 ★) | ULES-01439 (EUR) | NPJH-50332 (JPN ∞)";
            }
        }
        void ShowSub(int idx) {
            string acc = selectedGame == 2 ? "#FF9440" : "#44BAFF";
            for (int i = 0; i < 5; i++) {
                subPages[i].Visibility = i == idx ? Visibility.Visible : Visibility.Collapsed;
                tabBtns[i].Background = Hex(i == idx ? "#263659" : "#1C253C");
                tabBtns[i].BorderBrush = Hex(i == idx ? acc : "#2A3759");
            }
        }

        void EnterHub(int gIdx) {
            AutoDetectAssets();
            selectedGame = gIdx;
            var fadeOut = new DoubleAnimation(1.0, 0.0, new Duration(TimeSpan.FromMilliseconds(150)));
            fadeOut.Completed += (s, e) => {
                viewSelect.Visibility = Visibility.Collapsed;
                if (gIdx == 1) {
                    hdrTitle.Text = "PHANTASY STAR PORTABLE  //  ULUS-10410"; hdrTitle.Foreground = Hex("#44BAFF"); bgGrad.GradientStops[0].Color = Col("#0C1E3A");
                    heroTitle.Text = "Phantasy Star Portable"; heroTitle.Foreground = Hex("#44BAFF"); btnPlayNow.BorderBrush = Hex("#44BAFF");
                    string s1 = DetectIsoSerialAndVersion(cfg["psp1_iso"]); heroDesc.Text = "Detected ISO: " + s1 + (IsValidElf(cfg["psp1_eboot"]) ? "  [✔ EBOOT Ready]" : "  [⚡ Auto-Extract Ready]") + "\nCompatible Versions: USA (ULUS-10410 v1.00 ★), EUR (ULES-01218), JPN (ULJM-05309)\nFeatures: HD Render Scale, WinMM Continuous Audio, Right-Stick Camera & TCP Lobby Multiplayer.";
                    heroImg.Source = LoadBmp("psp1_cover.png");
                    lblBldTitle.Text = "Auto-Builder: Phantasy Star Portable (ULUS-10410)"; tbBldIso.Text = cfg["psp1_iso"]; tbBldEb.Text = cfg["psp1_eboot"];
                } else {
                    hdrTitle.Text = "PHANTASY STAR PORTABLE 2  //  ULUS-10529"; hdrTitle.Foreground = Hex("#FF9440"); bgGrad.GradientStops[0].Color = Col("#241322");
                    heroTitle.Text = "Phantasy Star Portable 2"; heroTitle.Foreground = Hex("#FF9440"); btnPlayNow.BorderBrush = Hex("#FF9440");
                    string s2 = DetectIsoSerialAndVersion(cfg["psp2_iso"]); heroDesc.Text = "Detected ISO: " + s2 + (IsValidElf(cfg["psp2_eboot"]) ? "  [✔ EBOOT Ready]" : "  [⚡ Auto-Extract Ready]") + "\nCompatible Versions: USA (ULUS-10529 v1.00 ★), EUR (ULES-01439), JPN Infinity (NPJH-50332)\nFeatures: 1080p HD Render, 60-from-30 Frame Interpolation, Right-Stick Camera & TCP Lobby Multiplayer.";
                    heroImg.Source = LoadBmp("psp2_cover.png");
                    lblBldTitle.Text = "Auto-Builder: Phantasy Star Portable 2 (ULUS-10529)"; tbBldIso.Text = cfg["psp2_iso"]; tbBldEb.Text = cfg["psp2_eboot"];
                }
                tbBldLog.Text = "Ready. ISO & EBOOT/ELF auto-detected.\n"; RefreshBuildChecks();
                ShowSub(0); PlayTheme(gIdx);
                viewGame.Opacity = 0; gameSlide.X = 48; viewGame.Visibility = Visibility.Visible;
                var dIn = new Duration(TimeSpan.FromMilliseconds(300));
                var ez = new CubicEase { EasingMode = EasingMode.EaseOut };
                viewGame.BeginAnimation(OpacityProperty, new DoubleAnimation(0.0, 1.0, dIn) { EasingFunction = ez });
                gameSlide.BeginAnimation(TranslateTransform.XProperty, new DoubleAnimation(48.0, 0.0, dIn) { EasingFunction = ez });
            };
            viewSelect.BeginAnimation(OpacityProperty, fadeOut);
        }
    }
}







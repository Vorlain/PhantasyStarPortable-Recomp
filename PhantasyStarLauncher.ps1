Add-Type -AssemblyName PresentationFramework
Add-Type -AssemblyName PresentationCore
Add-Type -AssemblyName WindowsBase
Add-Type -AssemblyName System.Windows.Forms

[xml]$xaml = @"
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="Phantasy Star Portable - PC Recompilation Launcher"
        Width="1240" Height="760" MinWidth="1040" MinHeight="680"
        WindowStartupLocation="CenterScreen"
        WindowStyle="None" ShowInTaskbar="True" Background="#0A0E18"
        ResizeMode="CanResizeWithGrip">
  <Window.Resources>
    <Style x:Key="NavBtn" TargetType="Button">
      <Setter Property="Background" Value="#1C253C"/>
      <Setter Property="Foreground" Value="#F2F6FF"/>
      <Setter Property="BorderBrush" Value="#2A3759"/>
      <Setter Property="BorderThickness" Value="1.5"/>
      <Setter Property="FontSize" Value="13"/>
      <Setter Property="FontWeight" Value="SemiBold"/>
      <Setter Property="Padding" Value="14,6"/>
      <Setter Property="Cursor" Value="Hand"/>
      <Setter Property="Template">
        <Setter.Value>
          <ControlTemplate TargetType="Button">
            <Border x:Name="bd" Background="{TemplateBinding Background}" BorderBrush="{TemplateBinding BorderBrush}" BorderThickness="{TemplateBinding BorderThickness}" CornerRadius="6">
              <ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center"/>
            </Border>
            <ControlTemplate.Triggers>
              <Trigger Property="IsMouseOver" Value="True">
                <Setter TargetName="bd" Property="Background" Value="#263556"/>
              </Trigger>
            </ControlTemplate.Triggers>
          </ControlTemplate>
        </Setter.Value>
      </Setter>
    </Style>
    <Style x:Key="ActionBtn" TargetType="Button" BasedOn="{StaticResource NavBtn}">
      <Setter Property="Background" Value="#1E2B47"/>
      <Setter Property="BorderBrush" Value="#44BAFF"/>
      <Setter Property="BorderThickness" Value="2"/>
    </Style>
    <Style TargetType="TextBox">
      <Setter Property="Background" Value="#0E131F"/>
      <Setter Property="Foreground" Value="#F2F6FF"/>
      <Setter Property="BorderBrush" Value="#324268"/>
      <Setter Property="BorderThickness" Value="1"/>
      <Setter Property="Padding" Value="6,4"/>
      <Setter Property="VerticalContentAlignment" Value="Center"/>
    </Style>
    <Style TargetType="ComboBox">
      <Setter Property="Height" Value="28"/>
    </Style>
    <Style TargetType="CheckBox">
      <Setter Property="Foreground" Value="#E6EEFF"/>
      <Setter Property="Margin" Value="0,4"/>
    </Style>
  </Window.Resources>

  <Border x:Name="RootBorder" CornerRadius="0" BorderBrush="#2A3A5E" BorderThickness="1.5" Background="#0A0E18">
    <Grid ClipToBounds="True">
      <Grid.Background>
        <LinearGradientBrush StartPoint="0,0" EndPoint="0,1">
          <GradientStop x:Name="BgGradTop" Color="#0E1930" Offset="0"/>
          <GradientStop Color="#080B14" Offset="1"/>
        </LinearGradientBrush>
      </Grid.Background>

      <!-- GPU Starfield Layer -->
      <Canvas x:Name="StarCanvas" IsHitTestVisible="False"/>

      <Grid>
        <Grid.RowDefinitions>
          <RowDefinition Height="64"/>
          <RowDefinition Height="*"/>
          <RowDefinition Height="28"/>
        </Grid.RowDefinitions>

        <!-- Borderless Draggable Top Bar -->
        <Border x:Name="TopBar" Grid.Row="0" Background="#121828" CornerRadius="12,12,0,0" BorderBrush="#222F4D" BorderThickness="0,0,0,1">
          <Grid Margin="22,0,14,0">
            <StackPanel VerticalAlignment="Center">
              <TextBlock x:Name="HeaderTitle" Text="PHANTASY STAR PORTABLE" FontSize="20" FontWeight="Bold" Foreground="#44BAFF"/>
              <TextBlock x:Name="HeaderSub" Text="Select a title below  |  Drag bar to move  |  F11: Fullscreen" FontSize="11.5" Foreground="#9EB0CE"/>
            </StackPanel>
            <StackPanel Orientation="Horizontal" HorizontalAlignment="Right" VerticalAlignment="Center">
              <Button x:Name="BtnMute" Content="Theme Audio: ON" Style="{StaticResource NavBtn}" BorderBrush="#3ACC84" Width="140" Height="34" Margin="0,0,8,0"/>
              <Button x:Name="BtnFull" Content="Fullscreen (F11)" Style="{StaticResource NavBtn}" BorderBrush="#44BAFF" Width="136" Height="34" Margin="0,0,14,0"/>
              <Button x:Name="BtnMin" Content="—" Style="{StaticResource NavBtn}" Width="36" Height="34" Margin="0,0,6,0"/>
              <Button x:Name="BtnClose" Content="✕" Style="{StaticResource NavBtn}" BorderBrush="#D9534F" Width="36" Height="34"/>
            </StackPanel>
          </Grid>
        </Border>

        <!-- Main Stage -->
        <Grid Grid.Row="1" Margin="24,16">
          <!-- VIEW 1: LARGE ARTWORK-ONLY SELECT SCREEN -->
          <Grid x:Name="ViewSelect" RenderTransformOrigin="0.5,0.5">
            <Grid.RenderTransform>
              <TranslateTransform x:Name="SelectSlide" X="0"/>
            </Grid.RenderTransform>
            <Grid.ColumnDefinitions>
              <ColumnDefinition Width="*"/>
              <ColumnDefinition Width="28"/>
              <ColumnDefinition Width="*"/>
            </Grid.ColumnDefinitions>

            <!-- PSP1 Cover Art Card -->
            <Border x:Name="CardPsp1" Grid.Column="0" CornerRadius="12" BorderBrush="#336699" BorderThickness="2" Background="#161E31" Cursor="Hand" IsHitTestVisible="True" Height="330" RenderTransformOrigin="0.5,0.5">
              <Border.RenderTransform>
                <ScaleTransform x:Name="ScalePsp1" ScaleX="1" ScaleY="1"/>
              </Border.RenderTransform>
              <Border.Effect>
                <DropShadowEffect x:Name="GlowPsp1" Color="#44BAFF" BlurRadius="18" ShadowDepth="0" Opacity="0.35"/>
              </Border.Effect>
              <Border CornerRadius="10" ClipToBounds="True">
                <Image x:Name="ImgCard1" Stretch="Uniform" RenderOptions.BitmapScalingMode="HighQuality"/>
              </Border>
            </Border>

            <!-- PSP2 Cover Art Card -->
            <Border x:Name="CardPsp2" Grid.Column="2" CornerRadius="12" BorderBrush="#995522" BorderThickness="2" Background="#161E31" Cursor="Hand" IsHitTestVisible="True" Height="330" RenderTransformOrigin="0.5,0.5">
              <Border.RenderTransform>
                <ScaleTransform x:Name="ScalePsp2" ScaleX="1" ScaleY="1"/>
              </Border.RenderTransform>
              <Border.Effect>
                <DropShadowEffect x:Name="GlowPsp2" Color="#FF9440" BlurRadius="18" ShadowDepth="0" Opacity="0.35"/>
              </Border.Effect>
              <Border CornerRadius="10" ClipToBounds="True">
                <Image x:Name="ImgCard2" Stretch="Uniform" RenderOptions.BitmapScalingMode="HighQuality"/>
              </Border>
            </Border>
          </Grid>
          <!-- VIEW 2: DEDICATED PER-GAME HUB -->
          <Grid x:Name="ViewGame" Visibility="Collapsed" Opacity="0">
            <Grid.RenderTransform>
              <TranslateTransform x:Name="GameSlide" X="48"/>
            </Grid.RenderTransform>
            <Grid.RowDefinitions>
              <RowDefinition Height="46"/>
              <RowDefinition Height="*"/>
            </Grid.RowDefinitions>
            <Border Grid.Row="0" Background="#141B2C" CornerRadius="8" BorderBrush="#243150" BorderThickness="1" Padding="6">
              <Grid>
                <Button x:Name="BtnBack" Content="← Game Select" Style="{StaticResource NavBtn}" HorizontalAlignment="Left" Width="136"/>
                <StackPanel Orientation="Horizontal" HorizontalAlignment="Center">
                  <Button x:Name="TabBtn0" Content="Play" Style="{StaticResource NavBtn}" Width="140" Margin="4,0"/>
                  <Button x:Name="TabBtn1" Content="Settings" Style="{StaticResource NavBtn}" Width="140" Margin="4,0"/>
                  <Button x:Name="TabBtn2" Content="Online / LAN" Style="{StaticResource NavBtn}" Width="140" Margin="4,0"/>
                  <Button x:Name="TabBtn3" Content="Mods" Style="{StaticResource NavBtn}" Width="140" Margin="4,0"/>
                  <Button x:Name="TabBtn4" Content="Auto-Builder" Style="{StaticResource NavBtn}" Width="140" Margin="4,0"/>
                </StackPanel>
              </Grid>
            </Border>
            <Border Grid.Row="1" Margin="0,12,0,0" Background="#141B2C" CornerRadius="10" BorderBrush="#243150" BorderThickness="1" Padding="22">
              <Grid>
                <Grid x:Name="Sub0">
                  <Grid.ColumnDefinitions>
                    <ColumnDefinition Width="560"/>
                    <ColumnDefinition Width="26"/>
                    <ColumnDefinition Width="*"/>
                  </Grid.ColumnDefinitions>
                  <StackPanel Grid.Column="0">
                    <Border CornerRadius="10" BorderBrush="#2E4068" BorderThickness="1.5" Height="315" ClipToBounds="True" Background="#0E131F">
                      <Image x:Name="HeroImg" Stretch="Uniform" RenderOptions.BitmapScalingMode="HighQuality"/>
                    </Border>
                    <Button x:Name="BtnPlayNow" Content="PLAY NOW" Style="{StaticResource ActionBtn}" Height="68" FontSize="20" FontWeight="Bold" Margin="0,18,0,0"/>
                  </StackPanel>
                  <StackPanel Grid.Column="2" VerticalAlignment="Top">
                    <TextBlock x:Name="HeroTitle" Text="Phantasy Star Portable" FontSize="26" FontWeight="Bold" Foreground="#44BAFF" TextWrapping="Wrap"/>
                    <TextBlock x:Name="HeroDesc" Text="" FontSize="13.5" Foreground="#9EB0CE" Margin="0,12,0,28" TextWrapping="Wrap" LineHeight="21"/>
                    <Button x:Name="BtnSaves" Content="Open Save Data Folder" Style="{StaticResource NavBtn}" Height="40" Margin="0,0,0,10"/>
                    <Button x:Name="BtnLogs" Content="Open Session Logs Folder" Style="{StaticResource NavBtn}" Height="40"/>
                  </StackPanel>
                </Grid>
                <Grid x:Name="Sub1" Visibility="Collapsed">
                  <Grid.RowDefinitions><RowDefinition Height="*"/><RowDefinition Height="46"/></Grid.RowDefinitions>
                  <Grid Grid.Row="0">
                    <Grid.ColumnDefinitions><ColumnDefinition Width="*"/><ColumnDefinition Width="16"/><ColumnDefinition Width="*"/></Grid.ColumnDefinitions>
                    <StackPanel Grid.Column="0">
                      <Border Background="#1B243B" CornerRadius="8" Padding="14" Margin="0,0,0,12">
                        <StackPanel>
                          <TextBlock Text="GRAPHICS &amp; DISPLAY" FontWeight="Bold" Foreground="#44BAFF" Margin="0,0,0,8"/>
                          <Grid Margin="0,3"><TextBlock Text="Renderer Backend:" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbRend" Width="160" HorizontalAlignment="Right"><ComboBoxItem Content="opengl"/><ComboBoxItem Content="d3d11"/></ComboBox></Grid>
                          <Grid Margin="0,3"><TextBlock Text="Render Resolution:" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbRes" Width="160" HorizontalAlignment="Right"><ComboBoxItem Content="1080p"/><ComboBoxItem Content="720p"/><ComboBoxItem Content="480p"/><ComboBoxItem Content="auto"/></ComboBox></Grid>
                          <Grid Margin="0,3"><TextBlock Text="Game Frame Rate:" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbFps" Width="160" HorizontalAlignment="Right"><ComboBoxItem Content="30"/><ComboBoxItem Content="60"/></ComboBox></Grid>
                          <Grid Margin="0,3"><TextBlock Text="Frame Interpolation:" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbInterp" Width="160" HorizontalAlignment="Right"><ComboBoxItem Content="60 from 30"/><ComboBoxItem Content="off"/></ComboBox></Grid>
                          <WrapPanel Margin="0,6,0,0">
                            <CheckBox x:Name="ChkVsync" Content="V-Sync" Width="130"/><CheckBox x:Name="ChkShowFps" Content="Show FPS" Width="130"/>
                            <CheckBox x:Name="ChkGpuVtx" Content="GPU Vertex Transform" Width="175"/><CheckBox x:Name="ChkGeThr" Content="GE Render Thread" Width="165"/>
                            <CheckBox x:Name="ChkConsole" Content="Show Debug Console" Width="180"/>
                          </WrapPanel>
                        </StackPanel>
                      </Border>
                      <Border Background="#1B243B" CornerRadius="8" Padding="14">
                        <StackPanel>
                          <TextBlock Text="AUDIO &amp; VOLUME" FontWeight="Bold" Foreground="#3ACC84" Margin="0,0,0,8"/>
                          <CheckBox x:Name="ChkAudio" Content="Enable In-Game Audio Output" Margin="0,0,0,6"/>
                          <Grid Margin="0,3"><TextBlock Text="Master Volume (%):" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbMVol" Width="130" HorizontalAlignment="Right"><ComboBoxItem Content="100"/><ComboBoxItem Content="90"/><ComboBoxItem Content="80"/><ComboBoxItem Content="70"/><ComboBoxItem Content="50"/><ComboBoxItem Content="25"/><ComboBoxItem Content="0"/></ComboBox></Grid>
                          <Grid Margin="0,3"><TextBlock Text="Music (BGM) Vol (%):" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbBgmVol" Width="130" HorizontalAlignment="Right"><ComboBoxItem Content="100"/><ComboBoxItem Content="85"/><ComboBoxItem Content="70"/><ComboBoxItem Content="50"/><ComboBoxItem Content="25"/><ComboBoxItem Content="0"/></ComboBox></Grid>
                          <Grid Margin="0,3"><TextBlock Text="SFX &amp; Voice Vol (%):" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbSfxVol" Width="130" HorizontalAlignment="Right"><ComboBoxItem Content="100"/><ComboBoxItem Content="85"/><ComboBoxItem Content="70"/><ComboBoxItem Content="50"/><ComboBoxItem Content="25"/><ComboBoxItem Content="0"/></ComboBox></Grid>
                        </StackPanel>
                      </Border>
                    </StackPanel>
                    <Border Grid.Column="2" Background="#1B243B" CornerRadius="8" Padding="14">
                      <StackPanel>
                        <TextBlock Text="CONTROLS &amp; KEYBINDS (Click box &amp; press key)" FontWeight="Bold" Foreground="#FF9440" Margin="0,0,0,8"/>
                        <Grid Margin="0,3"><TextBlock Text="Right-Stick Camera Speed:" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbRs" Width="140" HorizontalAlignment="Right"><ComboBoxItem Content="0.75"/><ComboBoxItem Content="1.0"/><ComboBoxItem Content="1.2"/><ComboBoxItem Content="1.5"/><ComboBoxItem Content="2.0"/></ComboBox></Grid>
                        <Grid Margin="0,3"><TextBlock Text="Analog Deadzone (%):" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbDz" Width="140" HorizontalAlignment="Right"><ComboBoxItem Content="10"/><ComboBoxItem Content="15"/><ComboBoxItem Content="20"/><ComboBoxItem Content="25"/><ComboBoxItem Content="30"/></ComboBox></Grid>
                        <CheckBox x:Name="ChkInvY" Content="Invert Right-Stick Y-Axis" Margin="0,6"/>
                        <Grid Margin="0,4"><TextBlock Text="In-Game Menu Key:" Foreground="#DCE6FA" VerticalAlignment="Center"/><TextBox x:Name="TbMenuKey" Width="110" HorizontalAlignment="Right" TextAlignment="Center"/></Grid>
                        <UniformGrid Columns="2" Margin="0,12,0,0">
                          <DockPanel Margin="0,4,10,4"><TextBlock Text="Cross (X):" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbCross" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="10,4,0,4"><TextBlock Text="Circle (O):" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbCircle" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="0,4,10,4"><TextBlock Text="Square ([]):" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbSquare" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="10,4,0,4"><TextBlock Text="Triangle (/):" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbTriangle" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="0,4,10,4"><TextBlock Text="L Trigger:" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbL" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="10,4,0,4"><TextBlock Text="R Trigger:" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbR" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="0,4,10,4"><TextBlock Text="Start:" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbStart" TextAlignment="Center"/></DockPanel>
                          <DockPanel Margin="10,4,0,4"><TextBlock Text="Select:" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><TextBox x:Name="TbSelect" TextAlignment="Center"/></DockPanel>
                        </UniformGrid>
                        <TextBlock Text="Xbox / PlayStation controllers map automatically via SDL3 with Right-Stick Camera active." Foreground="#9EB0CE" FontSize="11.5" TextWrapping="Wrap" Margin="0,14,0,0"/>
                      </StackPanel>
                    </Border>
                  </Grid>
                  <Button x:Name="BtnSaveSet" Grid.Row="1" Content="SAVE ALL SETTINGS" Style="{StaticResource NavBtn}" BorderBrush="#3ACC84" BorderThickness="2" Width="220" Height="38" HorizontalAlignment="Left" VerticalAlignment="Bottom"/>
                </Grid>

                <Grid x:Name="Sub2" Visibility="Collapsed">
                  <StackPanel MaxWidth="520" HorizontalAlignment="Left">
                    <TextBlock Text="AD-HOC / LAN MULTIPLAYER" FontSize="16" FontWeight="Bold" Foreground="#44BAFF" Margin="0,0,0,16"/>
                    <Grid Margin="0,6"><TextBlock Text="Multiplayer Mode:" Foreground="#DCE6FA" VerticalAlignment="Center"/><ComboBox x:Name="CbOnMode" Width="260" HorizontalAlignment="Right"><ComboBoxItem Content="Offline / Single-Player"/><ComboBoxItem Content="Host Ad-Hoc Room"/><ComboBoxItem Content="Join Ad-Hoc Room"/></ComboBox></Grid>
                    <Grid Margin="0,6"><TextBlock Text="Host / Peer IP:" Foreground="#DCE6FA" VerticalAlignment="Center"/><TextBox x:Name="TbIp" Width="260" HorizontalAlignment="Right"/></Grid>
                    <Grid Margin="0,6"><TextBlock Text="UDP/TCP Port:" Foreground="#DCE6FA" VerticalAlignment="Center"/><TextBox x:Name="TbPort" Width="140" HorizontalAlignment="Right"/></Grid>
                    <Grid Margin="0,6"><TextBlock Text="Player Nickname:" Foreground="#DCE6FA" VerticalAlignment="Center"/><TextBox x:Name="TbNick" Width="260" HorizontalAlignment="Right"/></Grid>
                    <CheckBox x:Name="ChkRev" Content="Enable Revised Lobby Mode (PSP2 Multi-Lobby)" Margin="0,12"/>
                    <Button x:Name="BtnSaveOn" Content="Save Online Settings" Style="{StaticResource NavBtn}" BorderBrush="#44BAFF" BorderThickness="2" Width="210" Height="40" HorizontalAlignment="Left" Margin="0,24,0,0"/>
                  </StackPanel>
                </Grid>

                <Grid x:Name="Sub3" Visibility="Collapsed">
                  <Grid.RowDefinitions><RowDefinition Height="*"/><RowDefinition Height="48"/></Grid.RowDefinitions>
                  <ListBox x:Name="LstMods" Grid.Row="0" Background="#0E131F" Foreground="#F2F6FF" BorderBrush="#2E4068"/>
                  <StackPanel Grid.Row="1" Orientation="Horizontal" VerticalAlignment="Bottom">
                    <Button x:Name="BtnApplyMods" Content="Apply Mod Toggles" Style="{StaticResource NavBtn}" BorderBrush="#3ACC84" Width="170" Height="38" Margin="0,0,10,0"/>
                    <Button x:Name="BtnAddMod" Content="Add Mod (.wasm / .dll)..." Style="{StaticResource NavBtn}" BorderBrush="#44BAFF" Width="195" Height="38" Margin="0,0,10,0"/>
                    <Button x:Name="BtnOpenMods" Content="Open Plugins Folder" Style="{StaticResource NavBtn}" Width="175" Height="38"/>
                  </StackPanel>
                </Grid>

                <Grid x:Name="Sub4" Visibility="Collapsed">
                  <Grid.RowDefinitions><RowDefinition Height="42"/><RowDefinition Height="36"/><RowDefinition Height="36"/><RowDefinition Height="*"/></Grid.RowDefinitions>
                  <Grid Grid.Row="0"><TextBlock x:Name="LblBldTitle" Text="Auto-Builder" FontSize="16" FontWeight="Bold" Foreground="#FF9440" VerticalAlignment="Center"/><Button x:Name="BtnBuildNow" Content="BUILD / RECOMPILE NOW" Style="{StaticResource ActionBtn}" BorderBrush="#FF9440" Width="240" Height="36" HorizontalAlignment="Right"/></Grid>
                  <DockPanel Grid.Row="1" Margin="0,4"><TextBlock Text="ISO Image:" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><Button x:Name="BtnBrIso" Content="Browse..." Style="{StaticResource NavBtn}" Width="86" DockPanel.Dock="Right" Margin="8,0,0,0"/><TextBox x:Name="TbBldIso"/></DockPanel>
                  <DockPanel Grid.Row="2" Margin="0,4"><TextBlock Text="EBOOT/ELF:" Foreground="#DCE6FA" Width="90" VerticalAlignment="Center"/><Button x:Name="BtnBrEb" Content="Browse..." Style="{StaticResource NavBtn}" Width="86" DockPanel.Dock="Right" Margin="8,0,0,0"/><TextBox x:Name="TbBldEb"/></DockPanel>
                  <TextBox x:Name="TbBldLog" Grid.Row="3" Margin="0,8,0,0" FontFamily="Consolas" FontSize="12" Foreground="#91EBAF" IsReadOnly="True" VerticalScrollBarVisibility="Auto" TextWrapping="Wrap" VerticalContentAlignment="Top"/>
                </Grid>
              </Grid>
            </Border>
          </Grid>
        </Grid>
        <TextBlock x:Name="StatusText" Grid.Row="2" Text="Select a game cover to begin." Foreground="#9EB0CE" FontSize="11.5" HorizontalAlignment="Center" VerticalAlignment="Center"/>
      </Grid>
    </Grid>
  </Border>
</Window>
"@

$reader = New-Object System.Xml.XmlNodeReader $xaml
$win = [Windows.Markup.XamlReader]::Load($reader)

$script:BaseDir = "D:\Games\Phantasy Star"; $script:ConfigPath = Join-Path $script:BaseDir "launcher_config.json"; $script:ArtDir = Join-Path $script:BaseDir "launcher_art"
$script:SelectedGame = 0; $script:Muted = $false
$script:Media = New-Object System.Windows.Media.MediaPlayer
$script:Media.add_MediaEnded({ $script:Media.Position = [TimeSpan]::Zero; $script:Media.Play() })

$script:Cfg = [ordered]@{
    psp1_iso="D:\Games\Phantasy Star\Phantasy Star Portable (USA).iso"; psp1_eboot="D:\Games\Phantasy Star\psp1_us_extracted\ULUS10410_BOOT.BIN"; psp1_exe="D:\Games\Phantasy Star\PSP1_Recomp\port\build\Release\psp1.exe"; psp1_dir="D:\Games\Phantasy Star\PSP1_Recomp"
    psp2_iso="D:\Games\Phantasy Star\2340 - Phantasy Star Portable 2 (USA).iso"; psp2_eboot="D:\Games\Phantasy Star\psp2_us_extracted\ULUS10529_EBOOT.BIN"; psp2_exe="D:\Games\Phantasy Star\PSP2I_Recomp\port\build\Release\psp2i.exe"; psp2_dir="D:\Games\Phantasy Star\PSP2I_Recomp"
    renderer="opengl"; resolution="1080p"; fps="30"; interp="60 from 30"; vsync=$true; show_fps=$false; gpu_vertex=$true; ge_thread=$true; show_console=$false
    enable_audio=$true; master_vol="100"; music_vol="85"; sfx_vol="100"; rs_speed="1.2"; deadzone="20"; invert_y=$false; menu_key="F1"
    bind_cross="K"; bind_circle="L"; bind_square="J"; bind_triangle="I"; bind_l="Q"; bind_r="E"; bind_start="Enter"; bind_select="Backspace"
    online_mode="Offline / Single-Player"; online_ip="127.0.0.1"; online_port="27312"; online_nick="Guardian"; revised_lobby=$false
}
if (Test-Path $script:ConfigPath) { try { (Get-Content $script:ConfigPath -Raw | ConvertFrom-Json).PSObject.Properties | ForEach-Object { if ($script:Cfg.Contains($_.Name)) { $script:Cfg[$_.Name] = $_.Value } } } catch {} }
function Save-Cfg { $script:Cfg | ConvertTo-Json -Depth 4 | Set-Content -Path $script:ConfigPath -Encoding UTF8 }

function Play-Theme($g) {
    $script:Media.Stop()
    if ($script:Muted -or $g -eq 0) { return }
    $wav = if ($g -eq 1) { Join-Path $script:ArtDir "psp1_theme.wav" } else { Join-Path $script:ArtDir "psp2_theme.wav" }
    if (Test-Path $wav) {
        $script:Media.Open([Uri]::new($wav))
        $script:Media.Volume = 0.22
        $script:Media.Play()
    }
}

function Find-El($n) { return $win.FindName($n) }
$TopBar = Find-El "TopBar"; $HeaderTitle = Find-El "HeaderTitle"; $HeaderSub = Find-El "HeaderSub"; $BgGradTop = Find-El "BgGradTop"
$BtnMute = Find-El "BtnMute"; $BtnFull = Find-El "BtnFull"; $BtnMin = Find-El "BtnMin"; $BtnClose = Find-El "BtnClose"; $StatusText = Find-El "StatusText"
$ViewSelect = Find-El "ViewSelect"; $SelectSlide = Find-El "SelectSlide"; $CardPsp1 = Find-El "CardPsp1"; $CardPsp2 = Find-El "CardPsp2"
$ScalePsp1 = Find-El "ScalePsp1"; $ScalePsp2 = Find-El "ScalePsp2"; $GlowPsp1 = Find-El "GlowPsp1"; $GlowPsp2 = Find-El "GlowPsp2"
$ImgCard1 = Find-El "ImgCard1"; $ImgCard2 = Find-El "ImgCard2"; $StarCanvas = Find-El "StarCanvas"

function Load-Bmp($path) {
    if (-not (Test-Path $path)) { return $null }
    $bmp = New-Object System.Windows.Media.Imaging.BitmapImage
    $bmp.BeginInit(); $bmp.UriSource = [Uri]::new($path); $bmp.CacheOption = "OnLoad"; $bmp.EndInit(); return $bmp
}
$ImgCard1.Source = Load-Bmp (Join-Path $script:ArtDir "psp1_hd.png")
$ImgCard2.Source = Load-Bmp (Join-Path $script:ArtDir "psp2_hd.png")

# GPU Starfield (60 FPS CompositionTarget.Rendering)
$rng = New-Object System.Random; $starNodes = @()
for ($i = 0; $i -lt 70; $i++) {
    $el = New-Object System.Windows.Shapes.Ellipse
    $sz = if ($i % 6 -eq 0) { 4 } else { 2 }
    $el.Width = $sz; $el.Height = $sz
    $el.Fill = if ($i % 6 -eq 0) { [System.Windows.Media.Brushes]::DeepSkyBlue } else { [System.Windows.Media.Brushes]::LightSteelBlue }
    $el.Opacity = 0.25 + $rng.NextDouble() * 0.65
    $x = $rng.NextDouble() * 1920; $y = $rng.NextDouble() * 1080
    [System.Windows.Controls.Canvas]::SetLeft($el, $x); [System.Windows.Controls.Canvas]::SetTop($el, $y)
    [void]$StarCanvas.Children.Add($el)
    $starNodes += [PSCustomObject]@{ El=$el; X=$x; Y=$y; Spd=(0.25 + $rng.NextDouble() * 0.85) }
}
[System.Windows.Media.CompositionTarget]::add_Rendering({
    $h = if ($win.ActualHeight -gt 0) { $win.ActualHeight } else { 760 }
    $w = if ($win.ActualWidth -gt 0) { $win.ActualWidth } else { 1240 }
    foreach ($s in $starNodes) {
        $s.Y -= $s.Spd
        if ($s.Y -lt -6) { $s.Y = $h + 6; $s.X = $rng.NextDouble() * $w }
        [System.Windows.Controls.Canvas]::SetTop($s.El, $s.Y)
    }
})

# Smooth GPU Hover Scale + Glow Animations
function Animate-Card($scaleObj, $glowObj, $targetScale, $targetGlow) {
    $dur = [System.Windows.Duration]::new([TimeSpan]::FromMilliseconds(220))
    $ease = New-Object System.Windows.Media.Animation.CubicEase; $ease.EasingMode = "EaseOut"
    $ax = New-Object System.Windows.Media.Animation.DoubleAnimation($targetScale, $dur); $ax.EasingFunction = $ease
    $ay = New-Object System.Windows.Media.Animation.DoubleAnimation($targetScale, $dur); $ay.EasingFunction = $ease
    $ag = New-Object System.Windows.Media.Animation.DoubleAnimation($targetGlow, $dur); $ag.EasingFunction = $ease
    $scaleObj.BeginAnimation([System.Windows.Media.ScaleTransform]::ScaleXProperty, $ax)
    $scaleObj.BeginAnimation([System.Windows.Media.ScaleTransform]::ScaleYProperty, $ay)
    $glowObj.BeginAnimation([System.Windows.Media.Effects.DropShadowEffect]::OpacityProperty, $ag)
}
$CardPsp1.add_MouseEnter({ Animate-Card $ScalePsp1 $GlowPsp1 1.035 0.90 })
$CardPsp1.add_MouseLeave({ Animate-Card $ScalePsp1 $GlowPsp1 1.000 0.35 })
$CardPsp2.add_MouseEnter({ Animate-Card $ScalePsp2 $GlowPsp2 1.035 0.90 })
$CardPsp2.add_MouseLeave({ Animate-Card $ScalePsp2 $GlowPsp2 1.000 0.35 })

$ViewGame = Find-El "ViewGame"; $GameSlide = Find-El "GameSlide"; $BtnBack = Find-El "BtnBack"
$TabBtns = @((Find-El "TabBtn0"),(Find-El "TabBtn1"),(Find-El "TabBtn2"),(Find-El "TabBtn3"),(Find-El "TabBtn4"))
$Subs = @((Find-El "Sub0"),(Find-El "Sub1"),(Find-El "Sub2"),(Find-El "Sub3"),(Find-El "Sub4"))
$HeroImg = Find-El "HeroImg"; $HeroTitle = Find-El "HeroTitle"; $HeroDesc = Find-El "HeroDesc"; $BtnPlayNow = Find-El "BtnPlayNow"
$BtnSaves = Find-El "BtnSaves"; $BtnLogs = Find-El "BtnLogs"
$CbRend = Find-El "CbRend"; $CbRes = Find-El "CbRes"; $CbFps = Find-El "CbFps"; $CbInterp = Find-El "CbInterp"
$ChkVsync = Find-El "ChkVsync"; $ChkShowFps = Find-El "ChkShowFps"; $ChkGpuVtx = Find-El "ChkGpuVtx"; $ChkGeThr = Find-El "ChkGeThr"; $ChkConsole = Find-El "ChkConsole"
$ChkAudio = Find-El "ChkAudio"; $CbMVol = Find-El "CbMVol"; $CbBgmVol = Find-El "CbBgmVol"; $CbSfxVol = Find-El "CbSfxVol"
$CbRs = Find-El "CbRs"; $CbDz = Find-El "CbDz"; $ChkInvY = Find-El "ChkInvY"; $TbMenuKey = Find-El "TbMenuKey"
$TbCross = Find-El "TbCross"; $TbCircle = Find-El "TbCircle"; $TbSquare = Find-El "TbSquare"; $TbTriangle = Find-El "TbTriangle"
$TbL = Find-El "TbL"; $TbR = Find-El "TbR"; $TbStart = Find-El "TbStart"; $TbSelect = Find-El "TbSelect"; $BtnSaveSet = Find-El "BtnSaveSet"
$CbOnMode = Find-El "CbOnMode"; $TbIp = Find-El "TbIp"; $TbPort = Find-El "TbPort"; $TbNick = Find-El "TbNick"; $ChkRev = Find-El "ChkRev"; $BtnSaveOn = Find-El "BtnSaveOn"
$LstMods = Find-El "LstMods"; $BtnApplyMods = Find-El "BtnApplyMods"; $BtnAddMod = Find-El "BtnAddMod"; $BtnOpenMods = Find-El "BtnOpenMods"
$LblBldTitle = Find-El "LblBldTitle"; $BtnBuildNow = Find-El "BtnBuildNow"; $TbBldIso = Find-El "TbBldIso"; $TbBldEb = Find-El "TbBldEb"; $BtnBrIso = Find-El "BtnBrIso"; $BtnBrEb = Find-El "BtnBrEb"; $TbBldLog = Find-El "TbBldLog"
function Set-ComboVal($cb, $val) { if(-not $cb){return}; foreach($it in $cb.Items){ if($it.Content.ToString() -eq $val){ $cb.SelectedItem = $it; return } }; if($cb.Items.Count -gt 0){ $cb.SelectedIndex = 0 } }
Set-ComboVal $CbRend $script:Cfg.renderer; Set-ComboVal $CbRes $script:Cfg.resolution; Set-ComboVal $CbFps $script:Cfg.fps; Set-ComboVal $CbInterp $script:Cfg.interp
$ChkVsync.IsChecked = [bool]$script:Cfg.vsync; $ChkShowFps.IsChecked = [bool]$script:Cfg.show_fps; $ChkGpuVtx.IsChecked = [bool]$script:Cfg.gpu_vertex; $ChkGeThr.IsChecked = [bool]$script:Cfg.ge_thread; $ChkConsole.IsChecked = [bool]$script:Cfg.show_console
$ChkAudio.IsChecked = [bool]$script:Cfg.enable_audio; Set-ComboVal $CbMVol $script:Cfg.master_vol; Set-ComboVal $CbBgmVol $script:Cfg.music_vol; Set-ComboVal $CbSfxVol $script:Cfg.sfx_vol
Set-ComboVal $CbRs $script:Cfg.rs_speed; Set-ComboVal $CbDz $script:Cfg.deadzone; $ChkInvY.IsChecked = [bool]$script:Cfg.invert_y; $TbMenuKey.Text = $script:Cfg.menu_key
$TbCross.Text = $script:Cfg.bind_cross; $TbCircle.Text = $script:Cfg.bind_circle; $TbSquare.Text = $script:Cfg.bind_square; $TbTriangle.Text = $script:Cfg.bind_triangle
$TbL.Text = $script:Cfg.bind_l; $TbR.Text = $script:Cfg.bind_r; $TbStart.Text = $script:Cfg.bind_start; $TbSelect.Text = $script:Cfg.bind_select
Set-ComboVal $CbOnMode $script:Cfg.online_mode; $TbIp.Text = $script:Cfg.online_ip; $TbPort.Text = $script:Cfg.online_port; $TbNick.Text = $script:Cfg.online_nick; $ChkRev.IsChecked = [bool]$script:Cfg.revised_lobby
foreach ($kb in @($TbMenuKey,$TbCross,$TbCircle,$TbSquare,$TbTriangle,$TbL,$TbR,$TbStart,$TbSelect)) { if($kb){ $kb.add_PreviewKeyDown({ param($s,$e); $e.Handled = $true; $s.Text = $e.Key.ToString() }) } }

$TopBar.add_MouseLeftButtonDown({ if ($win.WindowState -eq "Normal") { $win.DragMove() } })
$BtnMin.add_Click({ $win.WindowState = "Minimized" })
$BtnClose.add_Click({ $script:Media.Stop(); $win.Close() })
function Toggle-Full { if ($win.WindowState -eq "Maximized") { $win.WindowState = "Normal"; $BtnFull.Content = "Fullscreen (F11)" } else { $win.WindowState = "Maximized"; $BtnFull.Content = "Windowed (F11)" } }
$BtnFull.add_Click({ Toggle-Full })
$win.add_PreviewKeyDown({ param($s,$e) if ($e.Key -eq "F11") { Toggle-Full } })
$BtnMute.add_Click({ $script:Muted = -not $script:Muted; if ($script:Muted) { $BtnMute.Content = "Theme Audio: OFF"; $BtnMute.BorderBrush = "#64748B"; $script:Media.Stop() } else { $BtnMute.Content = "Theme Audio: ON"; $BtnMute.BorderBrush = "#3ACC84"; Play-Theme $script:SelectedGame } })

function Show-Sub($idx) { $acc = if ($script:SelectedGame -eq 2) { "#FF9440" } else { "#44BAFF" }; for ($i = 0; $i -lt 5; $i++) { $Subs[$i].Visibility = if ($i -eq $idx) { "Visible" } else { "Collapsed" }; $TabBtns[$i].Background = if ($i -eq $idx) { "#263659" } else { "#1C253C" }; $TabBtns[$i].BorderBrush = if ($i -eq $idx) { $acc } else { "#2A3759" } } }
for ($i = 0; $i -lt 5; $i++) { $c = $i; $TabBtns[$i].add_Click({ Show-Sub $c }.GetNewClosure()) }
function Get-ModDir { $wd = if ($script:SelectedGame -eq 1) { $script:Cfg.psp1_dir } else { $script:Cfg.psp2_dir }; return Join-Path $wd "port\build\Release\plugins" }
function Refresh-Mods { $LstMods.Items.Clear(); $dir = Get-ModDir; New-Item -ItemType Directory -Force -Path $dir | Out-Null; $files = Get-ChildItem -Path $dir -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '\.(wasm|dll)(\.disabled)?$' }; foreach ($f in $files) { $cb = New-Object System.Windows.Controls.CheckBox; $cb.Content = ($f.Name -replace '\.disabled$',''); $cb.IsChecked = (-not $f.Name.EndsWith(".disabled")); [void]$LstMods.Items.Add($cb) } }
$BtnApplyMods.add_Click({ $dir = Get-ModDir; foreach ($it in $LstMods.Items) { $n = $it.Content.ToString(); $on = [bool]$it.IsChecked; if ($on -and (Test-Path "$dir\$n.disabled")) { Rename-Item "$dir\$n.disabled" $n -Force } elseif (-not $on -and (Test-Path "$dir\$n")) { Rename-Item "$dir\$n" "$n.disabled" -Force } }; Refresh-Mods; $StatusText.Text = "Updated mod states." })
$BtnAddMod.add_Click({ $d = New-Object System.Windows.Forms.OpenFileDialog; $d.Filter = "Plugins (*.wasm;*.dll)|*.wasm;*.dll|All Files (*.*)|*.*"; if ($d.ShowDialog() -eq "OK") { $dir = Get-ModDir; New-Item -ItemType Directory -Force -Path $dir | Out-Null; Copy-Item $d.FileName $dir -Force; Refresh-Mods; $StatusText.Text = "Installed $(Split-Path -Leaf $d.FileName)" } })
$BtnOpenMods.add_Click({ $dir = Get-ModDir; New-Item -ItemType Directory -Force -Path $dir | Out-Null; Start-Process explorer.exe $dir })

function Enter-Hub($gIdx) {
    $script:SelectedGame = $gIdx; $dur = [System.Windows.Duration]::new([TimeSpan]::FromMilliseconds(320)); $ease = New-Object System.Windows.Media.Animation.CubicEase; $ease.EasingMode = "EaseOut"
    $fadeOut = New-Object System.Windows.Media.Animation.DoubleAnimation(1.0, 0.0, [System.Windows.Duration]::new([TimeSpan]::FromMilliseconds(160)))
    $fadeOut.add_Completed({
        $ViewSelect.Visibility = "Collapsed"
        if ($gIdx -eq 1) { $HeaderTitle.Text = "PHANTASY STAR PORTABLE  //  ULUS-10410"; $HeaderTitle.Foreground = "#44BAFF"; $BgGradTop.Color = "#0C1E3A"; $HeroTitle.Text = "Phantasy Star Portable"; $HeroTitle.Foreground = "#44BAFF"; $BtnPlayNow.BorderBrush = "#44BAFF"; $HeroDesc.Text = "Region: USA (ULUS-10410)`nEngine: Native PC Recompilation`nFeatures: HD Render Scale, WinMM Continuous Audio, Right-Stick Camera & LAN Multiplayer."; $HeroImg.Source = Load-Bmp (Join-Path $script:ArtDir "psp1_hd.png"); $LblBldTitle.Text = "Auto-Builder: Phantasy Star Portable (ULUS-10410)"; $TbBldIso.Text = $script:Cfg.psp1_iso; $TbBldEb.Text = $script:Cfg.psp1_eboot }
        else { $HeaderTitle.Text = "PHANTASY STAR PORTABLE 2  //  ULUS-10529"; $HeaderTitle.Foreground = "#FF9440"; $BgGradTop.Color = "#241322"; $HeroTitle.Text = "Phantasy Star Portable 2"; $HeroTitle.Foreground = "#FF9440"; $BtnPlayNow.BorderBrush = "#FF9440"; $HeroDesc.Text = "Region: USA (ULUS-10529)`nEngine: Native PC Recompilation`nFeatures: 1080p HD Render, 60-from-30 Frame Interpolation, Right-Stick Camera & LAN Multiplayer."; $HeroImg.Source = Load-Bmp (Join-Path $script:ArtDir "psp2_hd.png"); $LblBldTitle.Text = "Auto-Builder: Phantasy Star Portable 2 (ULUS-10529)"; $TbBldIso.Text = $script:Cfg.psp2_iso; $TbBldEb.Text = $script:Cfg.psp2_eboot }
        $TbBldLog.Text = "Click BUILD / RECOMPILE NOW to auto-extract ELF from ISO, emit C code, and compile.`n"; Refresh-Mods; Show-Sub 0; Play-Theme $gIdx
        $ViewGame.Opacity = 0; $GameSlide.X = 48; $ViewGame.Visibility = "Visible"
        $dIn = [System.Windows.Duration]::new([TimeSpan]::FromMilliseconds(320)); $eIn = New-Object System.Windows.Media.Animation.CubicEase; $eIn.EasingMode = "EaseOut"; $fadeIn = New-Object System.Windows.Media.Animation.DoubleAnimation(0.0, 1.0, $dIn); $fadeIn.EasingFunction = $eIn; $slideIn = New-Object System.Windows.Media.Animation.DoubleAnimation(48.0, 0.0, $dIn); $slideIn.EasingFunction = $eIn
        $ViewGame.BeginAnimation([System.Windows.UIElement]::OpacityProperty, $fadeIn); $GameSlide.BeginAnimation([System.Windows.Media.TranslateTransform]::XProperty, $slideIn)
    })
    $ViewSelect.BeginAnimation([System.Windows.UIElement]::OpacityProperty, $fadeOut)
}
$CardPsp1.add_MouseDown({ Enter-Hub 1 }); $ImgCard1.add_MouseDown({ Enter-Hub 1 }); $CardPsp2.add_MouseDown({ Enter-Hub 2 }); $ImgCard2.add_MouseDown({ Enter-Hub 2 })
$BtnBack.add_Click({ $script:SelectedGame = 0; $script:Media.Stop(); $HeaderTitle.Text = "PHANTASY STAR PORTABLE"; $HeaderTitle.Foreground = "#44BAFF"; $BgGradTop.Color = "#0E1930"; $ViewGame.Visibility = "Collapsed"; $ViewSelect.Opacity = 0; $ViewSelect.Visibility = "Visible"; $ViewSelect.BeginAnimation([System.Windows.UIElement]::OpacityProperty, (New-Object System.Windows.Media.Animation.DoubleAnimation(0.0, 1.0, [System.Windows.Duration]::new([TimeSpan]::FromMilliseconds(240))))) })
function Sync-Cfg {
    if ($script:SelectedGame -eq 1) { $script:Cfg.psp1_iso = $TbBldIso.Text; $script:Cfg.psp1_eboot = $TbBldEb.Text }
    elseif ($script:SelectedGame -eq 2) { $script:Cfg.psp2_iso = $TbBldIso.Text; $script:Cfg.psp2_eboot = $TbBldEb.Text }
    $script:Cfg.renderer = $CbRend.SelectedItem.Content.ToString(); $script:Cfg.resolution = $CbRes.SelectedItem.Content.ToString()
    $script:Cfg.fps = $CbFps.SelectedItem.Content.ToString(); $script:Cfg.interp = $CbInterp.SelectedItem.Content.ToString()
    $script:Cfg.vsync = [bool]$ChkVsync.IsChecked; $script:Cfg.show_fps = [bool]$ChkShowFps.IsChecked
    $script:Cfg.gpu_vertex = [bool]$ChkGpuVtx.IsChecked; $script:Cfg.ge_thread = [bool]$ChkGeThr.IsChecked; $script:Cfg.show_console = [bool]$ChkConsole.IsChecked
    $script:Cfg.enable_audio = [bool]$ChkAudio.IsChecked; $script:Cfg.master_vol = $CbMVol.SelectedItem.Content.ToString()
    $script:Cfg.music_vol = $CbBgmVol.SelectedItem.Content.ToString(); $script:Cfg.sfx_vol = $CbSfxVol.SelectedItem.Content.ToString()
    $script:Cfg.rs_speed = $CbRs.SelectedItem.Content.ToString(); $script:Cfg.deadzone = $CbDz.SelectedItem.Content.ToString()
    $script:Cfg.invert_y = [bool]$ChkInvY.IsChecked; $script:Cfg.menu_key = $TbMenuKey.Text
    $script:Cfg.bind_cross = $TbCross.Text; $script:Cfg.bind_circle = $TbCircle.Text; $script:Cfg.bind_square = $TbSquare.Text; $script:Cfg.bind_triangle = $TbTriangle.Text
    $script:Cfg.bind_l = $TbL.Text; $script:Cfg.bind_r = $TbR.Text; $script:Cfg.bind_start = $TbStart.Text; $script:Cfg.bind_select = $TbSelect.Text
    $script:Cfg.online_mode = $CbOnMode.SelectedItem.Content.ToString(); $script:Cfg.online_ip = $TbIp.Text; $script:Cfg.online_port = $TbPort.Text; $script:Cfg.online_nick = $TbNick.Text; $script:Cfg.revised_lobby = [bool]$ChkRev.IsChecked
    Save-Cfg
}
if ($BtnSaveSet) { $BtnSaveSet.add_Click({ Sync-Cfg; $StatusText.Text = "All graphics, audio & keybind settings saved." }) }
if ($BtnSaveOn)  { $BtnSaveOn.add_Click({ Sync-Cfg; $StatusText.Text = "Online / LAN settings saved." }) }
if ($BtnSaves)   { $BtnSaves.add_Click({ $wd = if ($script:SelectedGame -eq 1) { $script:Cfg.psp1_dir } else { $script:Cfg.psp2_dir }; $p = Join-Path $wd "GameData\ms\PSP\SAVEDATA"; New-Item -ItemType Directory -Force -Path $p | Out-Null; Start-Process explorer.exe $p }) }
if ($BtnLogs)    { $BtnLogs.add_Click({ $wd = if ($script:SelectedGame -eq 1) { $script:Cfg.psp1_dir } else { $script:Cfg.psp2_dir }; $p = Join-Path $wd "port\build\Release\logs"; New-Item -ItemType Directory -Force -Path $p | Out-Null; Start-Process explorer.exe $p }) }
if ($BtnBrIso)   { $BtnBrIso.add_Click({ $d = New-Object System.Windows.Forms.OpenFileDialog; $d.Filter = "PSP ISO (*.iso)|*.iso|All Files (*.*)|*.*"; if ($d.ShowDialog() -eq "OK") { $TbBldIso.Text = $d.FileName } }) }
if ($BtnBrEb)    { $BtnBrEb.add_Click({ $d = New-Object System.Windows.Forms.OpenFileDialog; $d.Filter = "BIN/ELF (*.bin)|*.bin|All Files (*.*)|*.*"; if ($d.ShowDialog() -eq "OK") { $TbBldEb.Text = $d.FileName } }) }

if ($BtnBuildNow) {
    $BtnBuildNow.add_Click({
        $isPsp1 = ($script:SelectedGame -eq 1); $BtnBuildNow.IsEnabled = $false; $TbBldLog.Clear()
        $tool = Join-Path $script:BaseDir "PSP2I_Recomp\psprecomp\build\tools\allegrexrecomp\Release\allegrexrecomp.exe"
        if ($isPsp1) { $proj=$script:Cfg.psp1_dir; $isoF=$TbBldIso.Text; $eb=$TbBldEb.Text; $hk=Join-Path $proj "port\hooks_psp1.txt"; $exeN="psp1.exe" }
        else         { $proj=$script:Cfg.psp2_dir; $isoF=$TbBldIso.Text; $eb=$TbBldEb.Text; $hk=Join-Path $proj "port\hooks_us.txt";   $exeN="psp2i.exe" }
        Sync-Cfg
        $need = -not (Test-Path $eb)
        if (-not $need) { $hb = [IO.File]::ReadAllBytes($eb) | Select-Object -First 4; if ($hb[0] -ne 0x7F -or $hb[1] -ne 0x45) { $need = $true } }
        if ($need) {
            $TbBldLog.AppendText("=== Step 0/4: Extracting ELF from ISO ===`n")
            $res = & python (Join-Path $script:BaseDir "extract_elf.py") $isoF $eb 2>&1 | Out-String
            $TbBldLog.AppendText($res + "`n")
            if ($LASTEXITCODE -ne 0) { $StatusText.Text = "ISO extraction failed."; $BtnBuildNow.IsEnabled = $true; return }
        }
        $TbBldLog.AppendText("=== Step 1/4: Emitting C ===`n" + (& $tool emit $eb (Join-Path $proj "port\gen") recomp --hooks $hk 2>&1 | Out-String) + "`n")
        $TbBldLog.AppendText("=== Step 2/4: CMake ===`n" + (& cmake -S (Join-Path $proj "port") -B (Join-Path $proj "port\build") -A x64 2>&1 | Out-String) + "`n")
        $TbBldLog.AppendText("=== Step 3/4: Compiling ===`n" + (& cmake --build (Join-Path $proj "port\build") --config Release 2>&1 | Out-String) + "`n")
        if ($isPsp1 -and (Test-Path (Join-Path $proj "port\build\Release\psp2i.exe"))) { Copy-Item (Join-Path $proj "port\build\Release\psp2i.exe") (Join-Path $proj "port\build\Release\psp1.exe") -Force }
        $TbBldLog.AppendText("=== BUILD COMPLETE ($exeN) ===`n"); $StatusText.Text = "Build complete: $exeN"; $BtnBuildNow.IsEnabled = $true
    })
}

if ($BtnPlayNow) {
    $BtnPlayNow.add_Click({
        Sync-Cfg; $script:Media.Stop()
        if ($script:SelectedGame -eq 1) { $exe=$script:Cfg.psp1_exe; $wd=$script:Cfg.psp1_dir; $eb=$script:Cfg.psp1_eboot; $iso=$script:Cfg.psp1_iso }
        else                            { $exe=$script:Cfg.psp2_exe; $wd=$script:Cfg.psp2_dir; $eb=$script:Cfg.psp2_eboot; $iso=$script:Cfg.psp2_iso }
        if (-not (Test-Path $exe)) { [System.Windows.MessageBox]::Show("Executable not found:`n$exe"); return }
        $gd = Join-Path $wd "GameData"; New-Item -ItemType Directory -Force -Path $gd | Out-Null
        @("mode=$($script:Cfg.online_mode)","ip=$($script:Cfg.online_ip)","port=$($script:Cfg.online_port)","nickname=$($script:Cfg.online_nick)","revised=$($script:Cfg.revised_lobby)") | Set-Content (Join-Path $gd "adhoc.cfg") -Encoding UTF8
        @("cross=$($script:Cfg.bind_cross)","circle=$($script:Cfg.bind_circle)","square=$($script:Cfg.bind_square)","triangle=$($script:Cfg.bind_triangle)","l=$($script:Cfg.bind_l)","r=$($script:Cfg.bind_r)","start=$($script:Cfg.bind_start)","select=$($script:Cfg.bind_select)","invert_y=$($script:Cfg.invert_y)") | Set-Content (Join-Path $gd "controls.cfg") -Encoding UTF8
        $env:PSP2I_DEADZONE = $script:Cfg.deadzone
        $args = @("--eboot","`"$eb`"","--iso","`"$iso`"","--renderer",$script:Cfg.renderer,"--resolution",$script:Cfg.resolution,"--fps",$script:Cfg.fps,"--rs-speed",$script:Cfg.rs_speed,"--menu-key",$script:Cfg.menu_key,"--vertex-work",$(if($script:Cfg.gpu_vertex){"gpu"}else{"cpu"}),"--ge-thread",$(if($script:Cfg.ge_thread){"on"}else{"off"}))
        if($script:Cfg.show_fps){$args+="--show-fps"}else{$args+="--hide-fps"}; if($script:Cfg.enable_audio){$args+="--audio"}else{$args+="--no-audio"}; if($script:Cfg.show_console){$args+="--console"}else{$args+="--no-console"}
        Start-Process -FilePath $exe -WorkingDirectory $wd -ArgumentList $args; $win.Close()
    })
}

$win.add_Closing({ try { $script:Media.Stop() } catch {} })
$app = New-Object System.Windows.Application
[void]$app.Run($win)


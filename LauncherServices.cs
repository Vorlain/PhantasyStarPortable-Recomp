using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Threading.Tasks;

namespace PhantasyStarLauncher {
    public class AchievementItem {
        public uint Id;
        public int Points;
        public bool Unlocked;
        public string Title;
        public string Desc;
        public string UnlockedAt;
    }

    public static class RetroAchievementStore {
        public static List<AchievementItem> Load(string gameDir, int gameId) {
            var list = gameId == 1 ? new List<AchievementItem> {
                new AchievementItem { Id = 10001, Points = 5,  Title = "DUMMY TEST: GURHAL SIGNAL", Desc = "Test achievement triggered via Launcher, F10, or F1 Menu" },
                new AchievementItem { Id = 10002, Points = 10, Title = "GUARDIAN RECRUIT", Desc = "Boot Phantasy Star Portable and initialize save RAM" },
                new AchievementItem { Id = 10003, Points = 15, Title = "FIELD DEPLOYMENT", Desc = "Enter a combat mission block on Parum, Neudaiz, or Moatoob" },
                new AchievementItem { Id = 10004, Points = 25, Title = "SEED PURIFIER", Desc = "Clear Story Act 1 and defeat the SEED vanguard" },
                new AchievementItem { Id = 10005, Points = 25, Title = "AD-HOC SQUADRON", Desc = "Connect with another Guardian in Multi-Mode" },
                new AchievementItem { Id = 10006, Points = 50, Title = "A-RANK HUNTER", Desc = "Reach Character Level 50 in Phantasy Star Portable" }
            } : new List<AchievementItem> {
                new AchievementItem { Id = 20001, Points = 5,  Title = "DUMMY TEST: CLAD-6 LINK", Desc = "Test achievement triggered via Launcher, F10, or F1 Menu" },
                new AchievementItem { Id = 20002, Points = 10, Title = "LITTLE WING MERCENARY", Desc = "Boot Phantasy Star Portable 2 on Clad-6" },
                new AchievementItem { Id = 20003, Points = 15, Title = "PHOTON CHAIN MASTER", Desc = "Enter an active mission field with your partner machinery" },
                new AchievementItem { Id = 20004, Points = 25, Title = "SUBSPACE EXPLORER", Desc = "Complete Episode 1 Chapter 1 with S-Rank clear" },
                new AchievementItem { Id = 20005, Points = 25, Title = "MULTI-LOBBY PIONEER", Desc = "Join or host an Online / Ad-Hoc Multi-Lobby session" },
                new AchievementItem { Id = 20006, Points = 50, Title = "VETERAN GUARDIAN", Desc = "Reach Character Level 100 in Phantasy Star Portable 2" }
            };

            string p = Path.Combine(gameDir, @"port\build\Release\achievements_psp" + gameId + ".json");
            if (!File.Exists(p)) p = Path.Combine(gameDir, "achievements_psp" + gameId + ".json");
            if (File.Exists(p)) {
                try {
                    string txt = File.ReadAllText(p);
                    foreach (var a in list) {
                        int idx = txt.IndexOf("\"id\": " + a.Id);
                        if (idx >= 0) {
                            string sub = txt.Substring(idx, Math.Min(260, txt.Length - idx));
                            a.Unlocked = sub.Contains("\"unlocked\": 1");
                        }
                    }
                } catch { }
            }
            return list;
        }

        public static void TriggerDummy(string gameDir, int gameId) {
            var list = Load(gameDir, gameId);
            if (list.Count > 0) {
                list[0].Unlocked = true;
                list[0].UnlockedAt = DateTime.Now.ToString("yyyy-MM-dd HH:mm");
            }
            Save(gameDir, gameId, list);
            foreach (var sub in new[] { gameDir, Path.Combine(gameDir, @"port\build\Release") }) {
                try { Directory.CreateDirectory(sub); File.WriteAllText(Path.Combine(sub, "ra_test_trigger.flag"), "1"); } catch { }
            }
        }

        public static void Save(string gameDir, int gameId, List<AchievementItem> list) {
            var sb = new StringBuilder();
            sb.AppendLine("{");
            sb.AppendLine("  \"game_id\": " + gameId + ",");
            sb.AppendLine("  \"achievements\": [");
            for (int i = 0; i < list.Count; i++) {
                var a = list[i];
                sb.AppendFormat("    {{\"id\": {0}, \"points\": {1}, \"unlocked\": {2}, \"title\": \"{3}\", \"desc\": \"{4}\", \"unlocked_at\": \"{5}\"}}{6}\r\n",
                    a.Id, a.Points, a.Unlocked ? 1 : 0, a.Title, a.Desc, a.UnlockedAt ?? "", (i + 1 < list.Count) ? "," : "");
            }
            sb.AppendLine("  ]");
            sb.AppendLine("}");
            foreach (var sub in new[] { gameDir, Path.Combine(gameDir, @"port\build\Release") }) {
                try { Directory.CreateDirectory(sub); File.WriteAllText(Path.Combine(sub, "achievements_psp" + gameId + ".json"), sb.ToString()); } catch { }
            }
        }
    }
    public class LobbyMember {
        public string Nick;
        public string Role;
        public int PingMs;
        public bool Ready;
    }

    public class RoomLobbyClient : IDisposable {
        TcpListener listener;
        TcpClient client;
        readonly List<TcpClient> clients = new List<TcpClient>();
        readonly Dictionary<TcpClient, LobbyMember> peers = new Dictionary<TcpClient, LobbyMember>();
        readonly object sync = new object();
        volatile bool running;
        public bool IsHost { get; private set; }
        public bool SelfReady { get; set; }
        public string SelfNick { get; set; }
        public List<LobbyMember> Snapshot = new List<LobbyMember>();
        public event Action<List<LobbyMember>, bool> StateUpdated;
        public event Action StartGameSignal;

        public void StartHost(int gamePort, string nick) {
            Stop();
            IsHost = true; SelfNick = nick; SelfReady = true; running = true;
            listener = new TcpListener(IPAddress.Any, gamePort + 1);
            listener.Start();
            Task.Run(() => AcceptLoop());
            Task.Run(() => HostPingLoop());
        }

        public async Task<bool> JoinRoom(string ip, int gamePort, string nick) {
            Stop();
            IsHost = false; SelfNick = nick; SelfReady = false; running = true;
            client = new TcpClient();
            await client.ConnectAsync(ip, gamePort + 1);
            Task.Run(() => JoinReadLoop());
            return true;
        }

        public void BroadcastStart() {
            if (!IsHost) return;
            lock (sync) {
                byte[] msg = Encoding.UTF8.GetBytes("START\n");
                foreach (var c in clients.ToList()) { try { c.GetStream().Write(msg, 0, msg.Length); } catch { } }
            }
        }

        void AcceptLoop() {
            while (running) {
                try {
                    var c = listener.AcceptTcpClient();
                    lock (sync) { clients.Add(c); peers[c] = new LobbyMember { Nick = "Guardian", Role = "JOINER", PingMs = 1, Ready = false }; }
                    Task.Run(() => ReadPeerLoop(c));
                } catch { if (!running) break; Thread.Sleep(100); }
            }
        }

        void ReadPeerLoop(TcpClient c) {
            var sr = new StreamReader(c.GetStream(), Encoding.UTF8);
            while (running && c.Connected) {
                try {
                    string line = sr.ReadLine();
                    if (line == null) break;
                    lock (sync) {
                        if (!peers.ContainsKey(c)) break;
                        var m = peers[c];
                        if (line.StartsWith("HELLO:")) {
                            var p = line.Split(':');
                            if (p.Length >= 2) m.Nick = p[1];
                            if (p.Length >= 3) m.Ready = p[2] == "1";
                        } else if (line.StartsWith("PONG:")) {
                            long t0;
                            if (long.TryParse(line.Substring(5), out t0))
                                m.PingMs = (int)Math.Max(1, (DateTime.UtcNow.Ticks - t0) / TimeSpan.TicksPerMillisecond);
                        }
                    }
                    PushHostRoster();
                } catch { break; }
            }
            lock (sync) { clients.Remove(c); peers.Remove(c); }
            PushHostRoster();
        }

        void HostPingLoop() {
            while (running) {
                try {
                    byte[] ping = Encoding.UTF8.GetBytes("PING:" + DateTime.UtcNow.Ticks + "\n");
                    lock (sync) { foreach (var c in clients.ToList()) { try { c.GetStream().Write(ping, 0, ping.Length); } catch { } } }
                    PushHostRoster();
                } catch { }
                Thread.Sleep(1000);
            }
        }

        void PushHostRoster() {
            var list = new List<LobbyMember> { new LobbyMember { Nick = SelfNick + " (YOU)", Role = "HOST", PingMs = 0, Ready = true } };
            var sb = new StringBuilder("ROSTER:");
            sb.AppendFormat("{0}|HOST|0|1;", SelfNick);
            lock (sync) {
                foreach (var kv in peers) {
                    list.Add(new LobbyMember { Nick = kv.Value.Nick, Role = "JOINER", PingMs = kv.Value.PingMs, Ready = kv.Value.Ready });
                    sb.AppendFormat("{0}|JOINER|{1}|{2};", kv.Value.Nick, kv.Value.PingMs, kv.Value.Ready ? 1 : 0);
                }
                sb.AppendLine();
                byte[] pkt = Encoding.UTF8.GetBytes(sb.ToString());
                foreach (var c in clients.ToList()) { try { c.GetStream().Write(pkt, 0, pkt.Length); } catch { } }
            }
            Snapshot = list;
            var ev = StateUpdated; if (ev != null) ev(list, list.All(x => x.Ready));
        }

        void JoinReadLoop() {
            var sr = new StreamReader(client.GetStream(), Encoding.UTF8);
            var ns = client.GetStream();
            while (running && client.Connected) {
                try {
                    byte[] hello = Encoding.UTF8.GetBytes("HELLO:" + SelfNick + ":" + (SelfReady ? "1" : "0") + "\n");
                    ns.Write(hello, 0, hello.Length);
                    string line = sr.ReadLine();
                    if (line == null) break;
                    if (line.StartsWith("PING:")) {
                        byte[] pong = Encoding.UTF8.GetBytes("PONG:" + line.Substring(5) + "\n");
                        ns.Write(pong, 0, pong.Length);
                    } else if (line.StartsWith("ROSTER:")) {
                        var list = new List<LobbyMember>();
                        foreach (var tok in line.Substring(7).Split(new[] { ';' }, StringSplitOptions.RemoveEmptyEntries)) {
                            var f = tok.Split('|');
                            if (f.Length >= 4) list.Add(new LobbyMember { Nick = f[0], Role = f[1], PingMs = int.Parse(f[2]), Ready = f[3] == "1" });
                        }
                        Snapshot = list;
                        var ev = StateUpdated; if (ev != null) ev(list, list.Count > 0 && list.All(x => x.Ready));
                    } else if (line == "START") {
                        var sev = StartGameSignal; if (sev != null) sev();
                    }
                } catch { break; }
            }
        }

        public void Stop() {
            running = false;
            try { if (listener != null) listener.Stop(); } catch { }
            try { if (client != null) client.Close(); } catch { }
            lock (sync) { foreach (var c in clients) try { c.Close(); } catch { } clients.Clear(); peers.Clear(); }
        }
        public void Dispose() { Stop(); }
    }

    public static class NetworkAutoHelper {
        public static string GetZeroTierIp() {
            try {
                foreach (var ni in NetworkInterface.GetAllNetworkInterfaces()) {
                    if (ni.OperationalStatus != OperationalStatus.Up) continue;
                    if (ni.Description.IndexOf("ZeroTier", StringComparison.OrdinalIgnoreCase) >= 0 ||
                        ni.Name.IndexOf("ZeroTier", StringComparison.OrdinalIgnoreCase) >= 0) {
                        foreach (var ua in ni.GetIPProperties().UnicastAddresses)
                            if (ua.Address.AddressFamily == AddressFamily.InterNetwork) return ua.Address.ToString();
                    }
                }
            } catch { }
            return null;
        }

        public static Tuple<string, string> DetectBestHostEndpoint(string baseDir, int port) {
            string zt = GetZeroTierIp();
            string upnpMsg = "", pubIp = "";
            try {
                var p = new Process {
                    StartInfo = new ProcessStartInfo {
                        FileName = "python", Arguments = "\"" + Path.Combine(baseDir, "upnp_helper.py") + "\" " + port,
                        RedirectStandardOutput = true, UseShellExecute = false, CreateNoWindow = true
                    }
                };
                p.Start();
                string outTxt = p.StandardOutput.ReadToEnd();
                p.WaitForExit(3500);
                foreach (var ln in outTxt.Split(new[] { '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries)) {
                    if (ln.StartsWith("PUBLIC_IP=")) pubIp = ln.Substring(10).Trim();
                    if (ln.StartsWith("MSG=")) upnpMsg = ln.Substring(4).Trim();
                }
            } catch { }
            if (!string.IsNullOrEmpty(zt)) return Tuple.Create(zt, "ZeroTier IPv4 (" + zt + ":" + port + ")");
            if (!string.IsNullOrEmpty(pubIp) && pubIp != "Unavailable") return Tuple.Create(pubIp, "UPnP Public IP (" + pubIp + ":" + port + ") | " + upnpMsg);
            return Tuple.Create("127.0.0.1", "LAN Fallback (127.0.0.1:" + port + ") | " + upnpMsg);
        }
    }
}


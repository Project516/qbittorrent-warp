# Using qBittorrent-WARP

How to configure, run and check qBittorrent-WARP. For an overview and install
instructions see the top-level [README](../README.md).

## How it works

On first run the engine downloads its two helpers, wgcf and wireproxy, and checks
each one against its pinned SHA-256 before it runs it. It registers a free
Cloudflare WARP account and runs a userspace WireGuard tunnel with a local
SOCKS5 endpoint on `127.0.0.1:40000`. The helpers are kept in the profile folder
and reused on later runs. The app stops the tunnel on exit.

libtorrent uses that SOCKS5 endpoint with remote hostname resolution, so peer
connections, tracker announces and their DNS go through the tunnel. DHT and UDP
trackers use the endpoint's UDP relay, so magnet links work. libtorrent drops
UDP while the relay is down instead of sending it directly. DHT bootstrap
hostnames are resolved with DNS over HTTPS through the tunnel, because
libtorrent would otherwise look them up with the system resolver.

The client's own HTTP traffic uses the same endpoint: torrent files added by
URL, RSS feeds and their images, the GeoIP database and search plugins. The
proxy settings in Options cannot change this.

A watchdog pauses all BitTorrent traffic while the SOCKS5 endpoint is
unreachable, including before the tunnel has finished starting, and resumes it
once the endpoint is back.

The engine also fetches `https://www.cloudflare.com/cdn-cgi/trace` through the
tunnel every few minutes. When these fetches keep failing, it restarts
wireproxy, because the SOCKS5 port stays open after the WireGuard session dies,
for example when the network route changes.

## Environment variables

All are optional:

```text
QBT_WARP_SOCKS_HOST   SOCKS5 host                       (default: 127.0.0.1)
QBT_WARP_SOCKS_PORT   SOCKS5 port                       (default: 40000)
QBT_WARP_KILLSWITCH   0 to disable the kill switch      (default: 1)
QBT_WARP_DISABLE      1 to disable enforcement entirely (development only)
```

The engine's wireproxy listens on the SOCKS5 host and port, and the client
connects to it there. To run two copies on one machine, put each AppImage in
its own directory, so each gets its own profile, and give each its own SOCKS
port. Copies that serve the Web UI also need their own `--webui-port`. On
start-up the log shows a line beginning with `[WARP]` with the active
configuration.

## First run

The engine needs `tar` with gzip support on `PATH` to unpack wireproxy. If it is
missing, helper installation logs an error and the kill switch keeps BitTorrent
traffic paused.

On the first launch the engine downloads and verifies the helpers, registers a
free WARP account, starts the tunnel and creates a `profile` folder beside the
binary holding all configuration, data and the engine. Later launches reuse
them. The log shows the progress:

```text
[WARP] Fetching engine helper (first run only): https://github.com/...
[WARP] Registering a free Cloudflare WARP account (first run only)...
[WARP] Userspace WARP tunnel engine started; SOCKS5 on 127.0.0.1:40000.
```

Until the SOCKS5 endpoint is reachable the kill switch keeps all transfers
paused.

## Headless ARM build

The `aarch64` AppImage on the Releases page is the headless build
(`qbittorrent-nox`). It has no graphical interface and is controlled through its
Web UI in a browser. It runs on any 64-bit ARM board with a 64-bit operating
system. The WARP tunnel, the kill switch and the portable `profile` folder work
the same as on the desktop build.

AppImages mount themselves with FUSE and need the `fusermount` tool. Most
systems have it. If yours does not, install it with `sudo apt install fuse3`, or
run the AppImage with `--appimage-extract-and-run`.

Download the `aarch64` zip onto the board, extract it and start it. Pass
`--confirm-legal-notice` so it does not wait for keyboard input on a machine you
reach over SSH:

```text
unzip qBittorrent-WARP-*-aarch64.AppImage.zip
chmod +x qBittorrent-WARP-*-aarch64.AppImage
./qBittorrent-WARP-*-aarch64.AppImage --confirm-legal-notice
```

The Web UI listens on port 8080. On the first start qbittorrent-nox prints a
randomly generated password for the `admin` account to its log:

```text
******** Information: The WebUI administrator username is: admin
******** Information: A temporary password is provided for this session: <password>
```

Browse to `http://<board-ip>:8080`, sign in with that password, then set your own
under Tools, Options, Web UI. On first run, wait a minute while it downloads
and verifies the helpers and brings the tunnel up. Until then the kill switch
keeps transfers paused.

To start it automatically on boot, create a systemd service. Put the AppImage in
its own directory (the `profile` folder is created next to it) and rename it to a
stable name so updates do not change the path:

```text
mkdir -p ~/qbittorrent-warp
mv qBittorrent-WARP-*-aarch64.AppImage ~/qbittorrent-warp/qBittorrent-WARP.AppImage
```

Write `/etc/systemd/system/qbittorrent-warp.service`, adjusting the user and path
to match your system:

```text
[Unit]
Description=qBittorrent-WARP (headless)
Wants=network-online.target
After=network-online.target nss-lookup.target

[Service]
Type=simple
User=youruser
WorkingDirectory=/home/youruser/qbittorrent-warp
ExecStart=/home/youruser/qbittorrent-warp/qBittorrent-WARP.AppImage --confirm-legal-notice
Restart=on-failure
TimeoutStopSec=1800
KillMode=mixed

[Install]
WantedBy=multi-user.target
```

`KillMode=mixed` sends the stop signal to the main process only. With the default,
systemd also stops the AppImage runtime, which unmounts the application while it
is still saving its state, and the process dies with SIGBUS.

Enable and start it, then read the first-run password from the journal:

```text
sudo systemctl enable --now qbittorrent-warp
journalctl -u qbittorrent-warp | grep -i password
```

## Verifying the tunnel

Confirm the SOCKS5 endpoint exits through WARP:

```text
curl --socks5-hostname 127.0.0.1:40000 https://www.cloudflare.com/cdn-cgi/trace
```

The reply should contain `warp=on` and a Cloudflare address. With a torrent
active, `ss -tnp | grep 40000` should show the client connected only to
`127.0.0.1:40000`, never directly to a peer. If a system WARP client such as
`warp-cli` is running, disconnect it first so the check reflects only the fork's
tunnel.

## Limitations

* WARP accepts no inbound connections. The client can reach peers that accept
  incoming connections, but other peers cannot connect to it. Transfers still
  work, with fewer peers.
* The helpers exist for Linux on x86_64 and arm64 only. On any other system the
  tunnel does not start and the kill switch keeps traffic paused.
* See also [What it protects, and what it does not](../README.md#what-it-protects-and-what-it-does-not).

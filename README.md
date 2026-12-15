# qBittorrent-WARP - qBittorrent routed through Cloudflare WARP

qBittorrent-WARP is a fork of qBittorrent that sends all of its traffic through
Cloudflare WARP. It is one portable AppImage. On first run it sets up its own
tunnel, with no root, no Docker and no change to the system network.

![Web UI transfer list downloading the Debian netinst image through the tunnel at 7.1 MiB/s](warp/images/webui-transfers.png)

## Description

Peer connections, tracker announces, DHT and their DNS go through the tunnel. A
kill switch pauses all transfers whenever the tunnel is down. In the default
SOCKS5 mode, the client's own HTTP traffic goes through the tunnel too: torrents
added by URL, RSS feeds and search plugins. A search plugin that starts its own
program, such as `curl`, is not covered. The opt-in interface mode does not
route the client's HTTP traffic; see
[Modes and fail-closed behaviour](warp/README.md#modes-and-fail-closed-behaviour).

On first run the app downloads and verifies two helper tools, registers a free
WARP account and starts a userspace WireGuard tunnel. It needs no shell scripts,
no root and no system changes. All configuration, data and the engine live in a
portable `profile` folder beside the AppImage. If that folder is missing and the
AppImage's directory is read-only, the app uses the normal per-user locations
instead.

This fork exists for privacy. It is not intended for, and does not condone,
copyright infringement.

## What it protects, and what it does not

qBittorrent-WARP hides your IP address from peers and trackers, and hides your
BitTorrent traffic from your ISP and local network. When the tunnel is in doubt,
it stops traffic instead of sending it directly.

It does not do these things:

* It is not anonymity. Cloudflare runs the tunnel and can see your traffic at its
  edge. Read Cloudflare's
  [WARP privacy policy](https://www.cloudflare.com/application/privacypolicy/)
  and decide whether you trust it.
* It does not replace a paid VPN that forwards a port. WARP accepts no inbound
  connections, so other peers cannot connect to you. Downloads still work, but
  with fewer peers, and seeding is weaker.
* Running BitTorrent on the free WARP tier may conflict with Cloudflare's
  [terms of service](https://www.cloudflare.com/application/terms/).
* It only covers qBittorrent. Other apps on the machine use the normal network.

## How traffic flows

```mermaid
flowchart LR
    subgraph app["qBittorrent-WARP (one process tree, no root)"]
        lt["libtorrent: peers, trackers, DHT, UDP trackers"]
        http["App HTTP in SOCKS5 mode: torrent URLs, RSS, search plugins"]
        ks["Kill switch: pauses transfers while the tunnel is down"]
        wp["wireproxy: SOCKS5 on 127.0.0.1:40000, userspace WireGuard"]
    end
    lt -- "SOCKS5, DNS resolved remotely" --> wp
    http -- SOCKS5 --> wp
    ks -. watches .-> wp
    wp -- WireGuard over UDP --> cf["Cloudflare WARP edge"]
    cf --> net["Peers and trackers"]
```

UPnP, NAT-PMP, Local Service Discovery and uTP are off, and anonymous mode is
on. These settings and the proxy are locked: the GUI, the Web UI and the
configuration file cannot change them. If the tunnel drops, connections fail
instead of falling back to a direct route.

## Compared with other setups

| | qBittorrent-WARP | qBittorrent behind Gluetun | System WARP client |
| --- | --- | --- | --- |
| What you install | One AppImage | Docker and a Compose stack | A system package and a root service |
| Root or extra privileges | None | Docker with `NET_ADMIN` and `/dev/net/tun` | Root |
| Scope | Only qBittorrent | Only containers that share its network | The whole machine |
| Kill switch | Pauses transfers, and the locked proxy blocks direct connections | Firewall inside the container | None for a single app |
| Inbound port forwarding | No | Yes, with some paid providers | No |
| Account and provider | Free WARP, registered automatically | Your own VPN provider | Free WARP or Zero Trust |

Gluetun with a paid VPN gives a kernel-level firewall and port forwarding. Use it
if you need those. qBittorrent-WARP is for a machine where you want one file
that works without Docker or root, on a desktop or a headless ARM board.

## What it downloads on first run

The app downloads two helpers on first run. They are not bundled in the
AppImage.

* [wgcf](https://github.com/ViRb3/wgcf) registers the free WARP account. It comes
  from the upstream wgcf releases.
* [wireproxy](https://github.com/pufferffish/wireproxy) runs the userspace
  WireGuard tunnel. The fork pins a build of an upstream commit that has a fix not
  yet released upstream. The `build_wireproxy.yaml` workflow builds it from that
  commit and publishes it as a prerelease of this repository.

The versions, download URLs and SHA-256 checksums are fixed in the source code
(`src/base/bittorrent/warpengine.cpp`). The app checks each download against its
checksum before it runs it. If a check fails, the helper is not run and the kill
switch keeps transfers paused. The pins and licenses are listed in
[warp/THIRD-PARTY-NOTICES.md](warp/THIRD-PARTY-NOTICES.md).

![Web UI execution log showing the WARP engine starting, the tunnel coming up and routing enforcement active](warp/images/webui-warp-log.png)

The AppImages are built by the [`release.yaml`](.github/workflows/release.yaml)
workflow on GitHub Actions from the tagged commit. Each release has a
`SHA256SUMS` file. Releases published from December 2026 also have a GitHub
build provenance attestation. To check that a download came from that workflow,
run:

```bash
gh attestation verify qBittorrent-WARP-*.AppImage.zip \
    --repo Project516/qbittorrent-warp \
    --signer-workflow Project516/qbittorrent-warp/.github/workflows/release.yaml
```

## What the fork changes

* Routes libtorrent through a self-contained userspace WARP tunnel (SOCKS5), with
  DNS resolved through the tunnel. Routing is locked and cannot be overridden from
  the GUI, the Web UI or the configuration file.
* Fails closed: a kill switch pauses traffic whenever the tunnel is down, and the
  client never falls back to a direct connection.
* Disables everything that touches the local network or leaks identity: UPnP,
  NAT-PMP, Local Service Discovery and uTP. It forces anonymous mode on. DHT,
  magnet links and UDP trackers work through the tunnel.
* Portable: configuration, data, logs and the engine live in a `profile` folder
  beside the binary, not in system locations. The app falls back to per-user
  locations only when that folder is missing and the directory is read-only.

See [warp/README.md](warp/README.md) for how it works, configuration, verification
and advanced setups.

## Installation

Prebuilt binaries are on the
[Releases](https://github.com/Project516/qbittorrent-warp/releases) page as
self-contained AppImages. Two builds are published:

* `x86_64`: desktop build with the graphical interface, for 64-bit Linux PCs.
* `aarch64`: headless build (`qbittorrent-nox`) for 64-bit ARM boards. It has no
  graphical interface and is used through its Web UI in a browser. See
  [warp/README.md](warp/README.md#headless-arm-build) for headless setup.

On a desktop, download the `x86_64` zip, extract it, make the AppImage
executable and run it. For the `aarch64` build, follow the
[headless setup](warp/README.md#headless-arm-build) instead.

```bash
unzip qBittorrent-WARP-*-x86_64.AppImage.zip
chmod +x qBittorrent-WARP-*-x86_64.AppImage
./qBittorrent-WARP-*-x86_64.AppImage
```

Nothing needs to be installed. A `profile` folder is created beside the
AppImage when its directory is writable. To build from source instead, see
[warp/README.md](warp/README.md#building-from-source).

To check that the tunnel works, see
[Verifying the tunnel](warp/README.md#verifying-the-tunnel).

## Documentation

* [warp/README.md](warp/README.md): the WARP engine, configuration, verification,
  building and advanced use.
* [warp/THIRD-PARTY-NOTICES.md](warp/THIRD-PARTY-NOTICES.md): bundled helper
  versions, checksums and licenses.
* `doc/`: qBittorrent man pages.

## Misc

This is an unofficial fork and is not affiliated with or endorsed by the
qBittorrent project. Report problems with the fork to this repository, not to the
upstream qBittorrent trackers.

Upstream project: <https://www.qbittorrent.org>
Upstream wiki:    <https://wiki.qbittorrent.org>

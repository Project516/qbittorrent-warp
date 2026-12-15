# Routing and fail-closed design

The fork has one egress path: the SOCKS5 endpoint that the engine's wireproxy
opens on loopback. Everything below keeps traffic on that path, or stops it.

## One path, even when it is down

libtorrent is pointed at the SOCKS5 endpoint at all times under enforcement,
including while wireproxy is starting or restarting. A dead proxy makes
connections fail. Handing libtorrent `proxy_type=none` at any moment would send
them out directly.

Egress is not bound to an interface, because a bind would block the connection
to the loopback proxy. The listener is pinned to an interface named `warp` that
the engine never creates, so libtorrent listens on no real network card. The
"invalid interface" log line is skipped under enforcement for that reason.

## Locked settings

`SessionImpl::applyWarpProxy` runs last in `loadLTSettings`, so it overrides
the user's values. The getters for Local Service Discovery, anonymous mode, the
network interface and "Resolve peer host names" report the enforced value, so
the GUI and the Web UI show what is in effect. The interface setters ignore
changes. The other setters still store the user's value, which takes effect
only when enforcement is off. Peer host names stay off because the lookups go
to the system resolver, outside the tunnel. `enablePortMapping` returns early,
because the port forwarder would turn UPnP and NAT-PMP back on.

## Kill switch and user pause

`m_warpPaused` is separate from the user's `m_isPaused`. `resume()` and the end
of startup leave the session paused while the kill switch holds it, and the
watchdog lifts only its own pause. The engine waits briefly at startup for the
SOCKS5 port, so a normal start does not begin with the kill switch engaged.

## DNS

Peers and trackers resolve through the proxy (`proxy_hostnames`). libtorrent
resolves DHT bootstrap hostnames with the system resolver, so
`Warp::BootstrapResolver` resolves them with DNS over HTTPS through the tunnel
and libtorrent gets only IP addresses. The bootstrap list stays empty until that
succeeds.

## The client's own traffic

Every network path in the client must use `Warp::socksProxy()` under
enforcement:

* `Net::DownloadManager`: torrents added by URL, RSS, the GeoIP database, the
  update check and search plugin installs.
* `HtmlBrowser`: images in RSS articles.
* `Net::SMTPClient`: email notifications.
* Search plugins: the `qbt_socks_proxy` environment variable, and a patch in
  `nova3/helpers.py` so `socket.create_connection` resolves through the proxy.

An upstream merge can add a `QNetworkAccessManager`, a socket or a DNS lookup
that bypasses these. Check new network code in every upstream sync.

The engine downloads the helpers directly, because the tunnel does not exist
yet. The SHA-256 pins protect those downloads.

## Tunnel probe

wireproxy keeps its SOCKS5 port open after the WireGuard session dies, so the
watchdog's port check alone would miss a dead tunnel. The engine fetches a
Cloudflare page through the proxy on a timer and restarts wireproxy after
repeated failures.

## Helper pins

When the fork needs a wireproxy fix that upstream has not released,
`build_wireproxy.yaml` builds the upstream commit with the patches in
`warp/wireproxy-patches/` and publishes it as a prerelease of this repository.
`update_warp_helpers.yaml` moves back to upstream releases once a newer one
ships. `warp/update-helper-pins.py` rewrites the pins in `warpengine.cpp` and
`warp/THIRD-PARTY-NOTICES.md` together, and `warp/lint.py` checks that they
match.

## Portable profile

Inside an AppImage, `applicationDirPath()` points into the read-only mount. The
fork places the `profile` folder beside the file named by `$APPIMAGE` instead.

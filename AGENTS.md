# qBittorrent-WARP

A fork of qBittorrent that sends all of its traffic through Cloudflare WARP. It
ships as one portable AppImage that sets up its own tunnel on first run: no
root, no system changes, no scripts. Two builds: the x86_64 desktop GUI, and the
aarch64 headless `qbittorrent-nox` for the Raspberry Pi. The project overview is
in [README.md](README.md); how the engine works is in
[warp/README.md](warp/README.md).

## Direction

- **Fail closed.** When the tunnel is in doubt, stop traffic. A stalled
  download is acceptable; a packet outside the tunnel is not. This covers the
  client's own HTTP traffic (torrent URLs, RSS, search plugins), not only
  BitTorrent.
- **Small diff against upstream.** Fork logic lives in
  `src/base/bittorrent/warp*.{h,cpp}`. Hooks in upstream files stay a few lines
  and start with a `// WARP fork:` comment, so upstream merges resolve quickly.
- **Zero setup.** Everything lives in the `profile` folder beside the AppImage.
  New features keep that true.
- **Runs on a Pi.** The headless build must stay light on CPU and memory.

## Glossary

- **Enforcement**: the locked routing rules (`Warp::isEnforced`). Only
  `QBT_WARP_DISABLE=1` turns it off, for development.
- **Engine**: `Warp::Engine`, which fetches the helpers, registers the WARP
  account and supervises wireproxy.
- **Helpers**: the pinned `wgcf` and `wireproxy` binaries, verified by SHA-256
  before they run. Pins change only through `update_warp_helpers.yaml` or
  `warp/update-helper-pins.py`.
- **Kill switch**: the session watchdog that pauses all torrents while the SOCKS5
  endpoint is unreachable.
- **Tunnel probe**: the engine's request through the tunnel that restarts
  wireproxy when the tunnel stops passing traffic.
- **Upstream sync**: `auto_update.yaml` merges each upstream stable tag into
  `warp`. Conflicts usually land in `src/base/bittorrent/sessionimpl.cpp`.

## Working in this repo

- The default branch is `warp`. Every merge that touches `src/`, `cmake/`,
  `dist/` or `CMakeLists.txt` publishes a release, so each such PR is a release.
- The merge gate is the `warp-merge-gate` ruleset: checks `Check` and
  `Build result`, and an approving review from `project516-review-bot` on the
  head commit.
- C++ style follows [CODING_GUIDELINES.md](CODING_GUIDELINES.md).
- Prove routing changes on a running build with the checks in
  [warp/README.md](warp/README.md#verifying-the-tunnel).

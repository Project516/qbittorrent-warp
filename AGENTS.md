# qBittorrent-WARP

A fork of qBittorrent that sends all of its traffic through Cloudflare WARP. It
ships as one portable AppImage that sets up its own tunnel on first run: no
root, no system changes, no scripts. Two builds: the x86_64 desktop GUI, and the
aarch64 headless `qbittorrent-nox` for ARM boards.

## What we keep

- **Fail closed.** When the tunnel is in doubt, stop traffic. A stalled
  download is acceptable; a packet outside the tunnel is not. This covers the
  client's own HTTP traffic (torrent URLs, RSS, search plugins), not only
  BitTorrent.
- **Small diff against upstream.** Fork logic lives in
  `src/base/bittorrent/warp*.{h,cpp}`. Hooks in upstream files stay a few lines
  and carry a `// WARP fork:` comment, so upstream merges resolve quickly.
- **Zero setup.** Everything lives in the `profile` folder beside the AppImage.
  New features keep that true.
- **Lightweight.** Keep CPU and memory use low.

## Terminology

- **Enforcement**: the locked routing rules (`Warp::isEnforced`). Only
  `QBT_WARP_DISABLE=1` turns it off, for development.
- **Engine**: `Warp::Engine`, which fetches the helpers, registers the WARP
  account and supervises wireproxy.
- **Helpers**: the pinned `wgcf` and `wireproxy` binaries, verified by SHA-256
  before they run.
- **Kill switch**: the session watchdog that pauses all torrents while the SOCKS5
  endpoint is unreachable.
- **Tunnel probe**: the engine's request through the tunnel that restarts
  wireproxy when the tunnel stops passing traffic.
- **Upstream sync**: `auto_update.yaml` merges each upstream stable tag into
  `warp`. Conflicts usually land in `src/base/bittorrent/sessionimpl.cpp`.

## Ways to hurt yourself

1. **Merging is releasing.** Every merge to `warp` that touches `src/`,
   `cmake/`, `dist/`, `CMakeLists.txt` or `release.yaml` publishes a release,
   and GUI users get an update prompt.
2. **Opening a path around the tunnel.** Any new `QNetworkAccessManager`,
   socket or DNS lookup bypasses WARP unless it uses `Warp::socksProxy()`.
   Upstream merges add these too. Read
   [routing.md](docs/internals/routing.md) before changing network code.
3. **Colliding with an installed copy.** A build creates its `profile` folder
   beside the binary and its wireproxy binds `127.0.0.1:40000`. If another copy
   already runs on the machine, the new one talks to that copy's tunnel. Run
   test builds from their own directory with their own `QBT_WARP_SOCKS_PORT`
   and `--webui-port`.
4. **Editing helper pins by hand.** Pins change only through
   `update_warp_helpers.yaml` or `warp/update-helper-pins.py`, which keep
   `warpengine.cpp` and `warp/THIRD-PARTY-NOTICES.md` in step.

## Verifying

- Run `python3 warp/lint.py` before you push. `prek run --all-files` runs it
  with the other file checks.
- CI owns the full build and the tests. Locally, follow
  [Building from source](README.md#building-from-source).
- Prove routing changes on a running build. Each PR's `CI - Ubuntu` run uploads
  both AppImages. Run one and do the checks in
  [Verifying the tunnel](warp/README.md#verifying-the-tunnel).

## Pull requests

- Open PRs against `warp`, the default branch.
- Conventional commit titles in plain language: `fix: magnet links resolve
  through the tunnel`.
- The body follows
  [.github/PULL_REQUEST_TEMPLATE.md](.github/PULL_REQUEST_TEMPLATE.md).
- The merge gate is the `warp-merge-gate` ruleset: checks `Check` and
  `Build result`, and an approving review from `project516-review-bot` on the
  head commit. `warp/lint.py` fails if either job name disappears.
- C++ style follows [CODING_GUIDELINES.md](CODING_GUIDELINES.md).

## Documentation

Most code changes need no doc change. Agents can read the code.

- `docs/internals/` holds decisions and their reasons, constraints that span
  files, and traps that are hard to see in the source. Do not enumerate
  settings, timeouts or files, narrate control flow, or append PR summaries.
- A local reason goes in a short code comment next to the code.
- When a decision changes, rewrite or remove the affected text. Do not append.
- `warp/README.md` is the user guide. Published release notes link to its
  headings, so keep its path and the `Headless ARM build` heading.
- Docs do not copy version numbers or limits that change with releases. User
  docs say what the reader needs in plain words and do not point at source
  files. Developer docs name the file that sets the value.

## Plans and work artifacts

- Do not commit plans, research notes or agent scratch files.
- Track work in GitHub issues. A merged PR is the record of the change.

## Where code lives

- `src/base/bittorrent/warpconfig.*`: enforcement settings and the SOCKS5
  endpoint.
- `src/base/bittorrent/warpengine.*`: the engine and the helper pins.
- `src/base/bittorrent/warpdns.*`: DHT bootstrap resolution through the tunnel.
- `// WARP fork:` hooks: `sessionimpl.cpp` (routing, kill switch), `application.cpp`
  (portable profile, engine start), `downloadmanager.cpp`, `htmlbrowser.cpp`,
  `searchpluginmanager.cpp`, `smtpclient.cpp`, `preferences.cpp` (peer host names),
  `programupdater.cpp` (fork release check).
- `warp/`: user guide, notices, maintenance scripts and `lint.py`.
- `.github/workflows/`: `release.yaml`, `auto_update.yaml`, `build_wireproxy.yaml`
  and the `update_*.yaml` pin bumps are the fork's. The rest are upstream's, with
  small edits.
- Everything else is upstream qBittorrent.

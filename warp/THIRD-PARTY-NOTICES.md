Third-party notices
===================

qBittorrent-WARP relies on two external, upstream tools to bring up its
userspace Cloudflare WARP tunnel. They are not bundled in this repository or in
the qBittorrent binary. On first run the engine downloads them from their
official GitHub releases at the pinned versions below and verifies each one
against a hard-coded SHA-256 before it is executed (see
src/base/bittorrent/warpengine.cpp). The downloads are stored in the portable
profile directory and reused on later runs.

The fork ships an x86_64 desktop build and an arm64 build (the headless
Raspberry Pi release), so each tool is pinned for both architectures and the
matching asset is chosen at runtime.

To update a tool, bump its version, download URLs and checksums together; the
checksums are taken from each release's published checksums.txt.

wgcf
----

Registers a free Cloudflare WARP account and generates a WireGuard profile.

* Project: <https://github.com/ViRb3/wgcf>
* Version: v2.3.1
* Asset (amd64): wgcf_2.3.1_linux_amd64
* SHA-256 (amd64): 4fb7a136aa470ece11d17949c7db07b040ec9c604742dc8680bcf1889f85d0c8
* Asset (arm64): wgcf_2.3.1_linux_arm64
* SHA-256 (arm64): 710ab2d8ac145d81a4cf0c11bdb0e05914f77ae2a45f67b87e718d84b4cb7301
* License: MIT

MIT License

Copyright (c) 2020 ViRb3

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

wireproxy
---------

A userspace WireGuard client that exposes a local SOCKS5 proxy.

* Project: <https://github.com/pufferffish/wireproxy>
* Version: v1.1.3+e00074911d2e.p1
* Source: upstream commit e00074911d2e8b23bac6b74703fa1a2b522cff2b, built
  reproducibly by .github/workflows/build_wireproxy.yaml with the patches in
  warp/wireproxy-patches/, and published as the fork prerelease
  wireproxy-v1.1.3-e00074911d2e-p1. v1.1.3 lacks the UDP relay fix that DHT and
  UDP trackers need; the next upstream release replaces this build.
* Asset (amd64):            wireproxy_linux_amd64.tar.gz
* SHA-256 (amd64, archive): d1cbca8a5202eefc8b437151d681d7eac202b73eaeae7364693482c74d6ee640
* SHA-256 (amd64, binary): 57b336629ab8ecd2ceef31676318411270f32969f436ff6aaae485df0b1bb628
* Asset (arm64):            wireproxy_linux_arm64.tar.gz
* SHA-256 (arm64, archive): 1e2c512f03701828f3ceb8652276ace03772f4aae638430bcc01ccbd52795d93
* SHA-256 (arm64, binary): 9d84d7a090dd40dd3dddec54e80aa30c809b44643529eff67af5eed6501404c9
* License: ISC

Copyright (c) 2026 Tsz Fung Wong <im@windtfw.com>

Permission to use, copy, modify, and distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

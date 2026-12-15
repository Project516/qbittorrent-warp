# Security policy

qBittorrent-WARP is a fork of qBittorrent that sends all of its traffic through
Cloudflare WARP. Report security problems in this fork here, not to the
qBittorrent team.

## Reporting a vulnerability

Do not open a public issue. Use this repository's private vulnerability
reporting: the **Security** tab, then **Report a vulnerability**.

Any traffic that leaves outside the tunnel while enforcement is on counts as a
vulnerability. That includes peer, tracker, DNS and HTTP traffic. So does a
problem with how the fork downloads or verifies its helper binaries.

Include what you can:

1. The release and the build (x86_64 GUI or aarch64 headless).
2. Steps to reproduce.
3. How you saw the traffic leave, such as `ss` output or a packet capture.
4. The impact.

## Scope

Only the latest release is supported. A vulnerability that is also present in
upstream qBittorrent and does not involve the fork's code should go to the
qBittorrent team as well, through
[their security policy](https://github.com/qbittorrent/qBittorrent/security/policy).

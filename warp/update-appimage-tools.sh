#!/usr/bin/env bash
# Usage: update-appimage-tools.sh. Needs gh (authenticated) and curl.
# Moves the AppImage packaging tools pinned in ci_ubuntu.yaml and release.yaml
# (linuxdeploy, its Qt and AppImage plugins, the AppImage type2 runtime) to the
# newest dated release of each and rewrites their SHA-256 sums. Prints one line
# per bumped tool; changes nothing when every pin is current.
set -euo pipefail

files=(.github/workflows/ci_ubuntu.yaml .github/workflows/release.yaml)
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
repos=(linuxdeploy/linuxdeploy linuxdeploy/linuxdeploy-plugin-qt
  linuxdeploy/linuxdeploy-plugin-appimage AppImage/type2-runtime)

for repo in "${repos[@]}"; do
  # Dated tags start with a digit; "continuous" and "old" are moving or legacy.
  latest="$(gh api "repos/${repo}/releases?per_page=50" --jq '.[].tag_name | select(test("^[0-9]"))' | sort -V | tail -n 1)"
  [ -n "$latest" ] || { echo "no dated release for ${repo}" >&2; exit 1; }

  current="$(grep -ohP "github\.com/${repo}/releases/download/\K[^/]+" "${files[@]}" | sort -u)"
  [ "$(wc -l <<<"$current")" = 1 ] || { echo "${repo} is pinned to several tags: ${current}" >&2; exit 1; }
  [ "$current" = "$latest" ] && continue

  grep -ohP "github\.com/${repo}/releases/download/${current}/\K\S+" "${files[@]}" | sort -u |
  while read -r asset; do
    curl -fsSL --retry 5 --retry-all-errors -o "${work}/${asset}" \
      "https://github.com/${repo}/releases/download/${latest}/${asset}"
    new_sum="$(sha256sum "${work}/${asset}" | cut -d' ' -f1)"
    published="$(gh api "repos/${repo}/releases/tags/${latest}" \
      --jq ".assets[] | select(.name == \"${asset}\") | .digest // empty")"
    if [ -n "$published" ] && [ "$published" != "sha256:${new_sum}" ]; then
      echo "${asset} does not match its published digest ${published}" >&2
      exit 1
    fi
    sed -i -E "s|[0-9a-f]{64}  ${asset}\"|${new_sum}  ${asset}\"|" "${files[@]}"
  done
  sed -i "s|github.com/${repo}/releases/download/${current}/|github.com/${repo}/releases/download/${latest}/|g" "${files[@]}"
  echo "${repo}: ${current} -> ${latest}"
done

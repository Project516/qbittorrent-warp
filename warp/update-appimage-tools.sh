#!/usr/bin/env bash
# Usage: update-appimage-tools.sh. Needs gh (authenticated, with write access to
# GH_REPO for the runtime mirror) and curl.
# Updates the AppImage packaging tools pinned in ci_ubuntu.yaml and release.yaml
# and rewrites their SHA-256 sums. Prints one line per updated tool; changes
# nothing when every pin is current.
#   * linuxdeploy and its Qt and AppImage plugins: newest dated release.
#   * AppImage type2 runtime: upstream's continuous build, which carries fixes no
#     dated release has. Its assets are replaced in place, so each build is
#     mirrored unchanged into a prerelease of GH_REPO named after the upstream
#     commit, and the workflows pin that.
set -euo pipefail

files=(.github/workflows/ci_ubuntu.yaml .github/workflows/release.yaml)
mirror_repo="${GH_REPO:-Project516/qbittorrent-warp}"
fetch=(curl -fsSL --connect-timeout 20 --max-time 300 --retry 5 --retry-all-errors)
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

for repo in linuxdeploy/linuxdeploy linuxdeploy/linuxdeploy-plugin-qt linuxdeploy/linuxdeploy-plugin-appimage; do
  # Dated tags start with a digit; "continuous" is a moving build.
  latest="$(gh api "repos/${repo}/releases?per_page=50" --jq '.[].tag_name | select(test("^[0-9]"))' | sort -V | tail -n 1)"
  [ -n "$latest" ] || { echo "no dated release for ${repo}" >&2; exit 1; }

  current="$(grep -ohP "github\.com/${repo}/releases/download/\K[^/]+" "${files[@]}" | sort -u)"
  [ "$(wc -l <<<"$current")" = 1 ] || { echo "${repo} is pinned to several tags: ${current}" >&2; exit 1; }
  [ "$current" = "$latest" ] && continue

  grep -ohP "github\.com/${repo}/releases/download/${current}/\K\S+" "${files[@]}" | sort -u |
  while read -r asset; do
    "${fetch[@]}" -o "${work}/${asset}" "https://github.com/${repo}/releases/download/${latest}/${asset}"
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

upstream=AppImage/type2-runtime
commit="$(gh api "repos/${upstream}/releases/tags/continuous" --jq .target_commitish)"
[[ "$commit" =~ ^[0-9a-f]{40}$ ]] || { echo "unexpected continuous target: ${commit}" >&2; exit 1; }
tag="appimage-runtime-${commit:0:12}"
current="$(grep -ohP "github\.com/${mirror_repo}/releases/download/\Kappimage-runtime-[0-9a-f]+" "${files[@]}" | sort -u || true)"
# Done only when every runtime URL points at this mirror, so a run that stopped
# halfway through the rewrite is finished by the next one.
all_pins="$(grep -ohP "https://github\.com/\S+/runtime-(x86_64|aarch64)\b" "${files[@]}" | sort -u)"
[ "$all_pins" = "$(printf 'https://github.com/%s/releases/download/%s/runtime-%s\n' \
  "$mirror_repo" "$tag" aarch64 "$mirror_repo" "$tag" x86_64)" ] && exit 0

for arch in x86_64 aarch64; do
  asset="runtime-${arch}"
  "${fetch[@]}" -o "${work}/${asset}" "https://github.com/${upstream}/releases/download/continuous/${asset}"
  published="$(gh api "repos/${upstream}/releases/tags/continuous" \
    --jq ".assets[] | select(.name == \"${asset}\") | .digest // empty")"
  [ "$published" = "sha256:$(sha256sum "${work}/${asset}" | cut -d' ' -f1)" ] \
    || { echo "${asset} does not match its published digest '${published}'" >&2; exit 1; }
done
# A rebuild between the lookup and the downloads would mix two builds.
[ "$(gh api "repos/${upstream}/releases/tags/continuous" --jq .target_commitish)" = "$commit" ] \
  || { echo "continuous moved during the download; run again" >&2; exit 1; }

# An interrupted "gh release create" leaves an unpublished draft; start over.
if [ "$(gh release view "$tag" -R "$mirror_repo" --json isDraft --jq .isDraft 2>/dev/null)" = "true" ]; then
  gh release delete "$tag" -R "$mirror_repo" --yes
fi

if gh release view "$tag" -R "$mirror_repo" >/dev/null 2>&1; then
  # Reuse an earlier mirror of the same commit only if it holds the same bytes.
  mkdir "${work}/existing"
  gh release download "$tag" -R "$mirror_repo" -D "${work}/existing" -p 'runtime-*'
  for arch in x86_64 aarch64; do
    cmp -s "${work}/runtime-${arch}" "${work}/existing/runtime-${arch}" \
      || { echo "${tag} already exists with different runtime-${arch}" >&2; exit 1; }
  done
else
  gh release create "$tag" -R "$mirror_repo" --prerelease \
    --title "AppImage runtime ${commit:0:12} (mirror)" \
    --notes "Unchanged copies of the AppImage type2 runtime from AppImage/type2-runtime's continuous build at commit ${commit}, checked against GitHub's published digests. ci_ubuntu.yaml and release.yaml pin them by SHA-256. This is not a qBittorrent-WARP release." \
    "${work}/runtime-x86_64" "${work}/runtime-aarch64"
fi

for arch in x86_64 aarch64; do
  sum="$(sha256sum "${work}/runtime-${arch}" | cut -d' ' -f1)"
  sed -i -E \
    -e "s|https://github\.com/[^ ]+/releases/download/[^/ ]+/runtime-${arch}|https://github.com/${mirror_repo}/releases/download/${tag}/runtime-${arch}|" \
    -e "s|[0-9a-f]{64}  runtime-${arch}\"|${sum}  runtime-${arch}\"|" \
    "${files[@]}"
done
echo "AppImage runtime: ${current:-dated release} -> ${tag}"

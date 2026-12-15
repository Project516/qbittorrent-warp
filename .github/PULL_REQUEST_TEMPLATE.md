<!-- rumdl-disable-file MD041 -->
<!--
Use a conventional commit title in plain language, such as
"fix: magnet links resolve through the tunnel". Solve one problem per PR.
A merge that touches src/, cmake/, dist/, CMakeLists.txt or
.github/workflows/release.yaml publishes a release.
-->

## Problem

<!-- The problem in a sentence or two. Include the expected behavior and how to
reproduce it where relevant. -->

## Change

<!-- How this fixes the problem. If it touches upstream files, keep each hook a
few lines and mark it with a `// WARP fork:` comment. -->

## Verification

<!-- The checks you ran and what you saw. Routing changes need the checks in
warp/README.md, "Verifying the tunnel", on a running build. Say what you could
not check. "Tests kept: none" is fine when a fix does not need a lasting test. -->

## Noticed, not fixed

<!-- Optional. Problems you found on the way and left alone. -->

# Mock Theta panel replay

[isomorphismes/mock-theta PR #3, “Qualify whole-panel interaction and prepare maintained-build handoff”](https://github.com/isomorphismes/mock-theta/pull/3)

[The visual contract](https://github.com/isomorphisms/flexible-pipes/issues/164) identifies the six supplied source images. The [manifest](https://github.com/isomorphisms/flexible-pipes/blob/2ce21893ee7e6ca6f60bc3f066ee7fae53d775e1/assets/mock-theta-blog/source-manifest.tsv) identifies the original panel and both red-arrow transitions. The supplied A₅ close-up shows degrees 1–4 and 6–9 on two parallel diagonals at rows 1–4, starting with row 0 at the top.

## Reproduce

Use absolute paths without spaces. Set `PROBE` to the directory containing this Makefile, `CORE` to a checkout's `icky` directory and `FRAMES` to the directory containing both extracted PPM files.

- Get the [host frames from the current ICK run](https://github.com/isomorphismes/mock-theta/actions/runs/37885982829/artifacts/11597286038). The ZIP SHA-256 is `cba92894ee5b4cfd3c4c51b39b66d812398ddacfaf2d8031e7cf23ee8438d317`.
- For an exact-head rerun use [50b8ee6f](https://github.com/isomorphismes/mock-theta/tree/50b8ee6f8c9fa24e7b20eb777372ad1079fcde2f/icky) and the [qualified ICK host compiler](https://github.com/isomorphisms/ai-ci/tree/ba3ff90023b09e525313793554edecf2141ff95b/ick-host). Run `make -B -C "$PROBE" current CORE="$CORE" FRAMES="$FRAMES" ICK_HOST_CC="$ICK_HOST_CC"`. This custom probe was not run locally with ICK.
- For the independent comparison used here, select [3298eba5](https://github.com/isomorphismes/mock-theta/tree/3298eba5101a1b81057ede38235e2ce0deae6e46/icky), the unmodified predecessor. Run `make -B -C "$PROBE" comparison CORE="$CORE" FRAMES="$FRAMES"`. This path uses host GCC 14.2 to examine that earlier source only. Its header is identical. Its core differs from the reviewed head only by 43 division glyphs. Neither file is rewritten.
- Each target verifies the selected source bytes and both PPM hashes before compiling. The executable exits 1 for an observed drawing failure, 2 for a failed control and 0 for no detected failure. Make reports a failed command for either nonzero result. Compare the output with `observed.tsv`.

## Interpretation

The two archived current-head frames exercise the finished diagram and a fifth-panel drag. Both matched the comparison renderer byte for byte. The test reads all 50 signs and the last two panel colors from the verified final framebuffer. The row is correct. A₂ is red and A₁ purple. The illustration uses purple and black respectively.

The remaining checks exercise two frames missing from that archive. They are host comparison results corroborated by the unchanged [preview layout](https://github.com/isomorphismes/mock-theta/blob/50b8ee6f8c9fa24e7b20eb777372ad1079fcde2f/icky/tetris_core.c#L472-L494) and [drawing order](https://github.com/isomorphismes/mock-theta/blob/50b8ee6f8c9fa24e7b20eb777372ad1079fcde2f/icky/tetris_core.c#L821-L834).

1. All eight A₅ singleton signs are drawn in row zero. None is on its diagonal.
2. On a 576 × 1152 surface, the first drag begins at (121,129). At (121,282) the entire green release area has disappeared, 51 pixels before the pointer reaches its top. Moving to (121,333) and releasing commits once with no green cue remaining. The test checks the original target color as a diagnostic for this version. Future implementations could instead draw a persistent outline or instructions.

This is a regression witness for the reviewed revisions. It cannot certify an updated design after pixel changes. No physical device or APK was run.

## Blank comparison control

In a disposable copy of the predecessor only, blank.patch inserts one early return at the entry to mock_theta_render_rgba. The unmodified host suite builds against this copy with that revision's icky/tests/tetris_core_test.c and include directory. I ran that comparison with arguments 576 1152 5 0 and a fresh PPM output path. All checks exited successfully as recorded in blank-result.txt. Every RGB triplet after the P6 header was 78 56 34, the unchanged sentinel. No current ICK source or saved artifact was patched. This tests whether the suite would catch missing drawing, not whether the delivered app draws an empty screen.

# True Nature · Gulls

The two gulls in the coastal engraving lift off together, alternate wingbeats
with gliding and bank over the bay. Each wing bends at the wrist. Short pen
strokes suggest feathers in the same warm ink as the print.

## Playback

The player bundles `gulls.js` with the water and lyric clock. Call
`createGulls(image)` once with the decoded coastal print. It samples nearby
sky hatching to make two small patches that cover only the stationary gulls.

Draw each patch once with `ctx.drawImage(patch.canvas, patch.x, patch.y)` on
the background layer. On a separate transparent layer, clear the previous
frame and call `draw(ctx, song.currentTime, shoreCue(song.currentTime))`.
Both layers use the print's 2904 × 1080 coordinates. All drawing fits within
a 950 × 385 region starting at (1760, 0).

At either end of the recording the original linework is visible. The
`flight` cue lifts the pair and strengthens the wingbeat without moving the
recording clock. Pausing or seeking needs no special handling. The layer
uses no separate images, downloads or timers.

Run `node --test gulls.test.cjs` to check placement, timing and replay.

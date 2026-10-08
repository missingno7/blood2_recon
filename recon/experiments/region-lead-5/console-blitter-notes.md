# Console text blitter hypothesis

Target: Client.exe RVA `0x15f10`, native extent 454 bytes. The fragment is a
private ordinary-C++ translation of `candidates/region-lead-5/console-native.asm`.
The prototype and field layout were supplied by the parent and remain parent
ABI decisions. No canonical file or shared header was changed; no build,
search, or gate was run.

The listing calls `RenderStruct` format at `+0xa4`, returning an integer. Value
1 takes the 1555 bit path; all other values take 565. Width and height are read
at `+0x34` and `+0x38`. Lock at `+0xc4` receives clip left, top, right, bottom,
then output `WORD**` pixels and `int*` pitch; a false result returns without
unlock. Successful locks always reach unlock at `+0xc8`, including an empty
string.

The native rejects a negative text top, a clip bottom at or beyond screen
height, and `top + fontHeight` at or beyond screen height before locking. It
measures text before those checks. Character bytes are interpreted as signed:
high-bit bytes are skipped without advancing X. Each ordinary byte indexes the
WORD offset and width tables. A negative current X or glyph right edge at or
beyond screen width skips that glyph without advancing X. The rectangle right
edge is only passed to lock. For each accepted glyph, source rows use
`glyphOffset + row * (fontPitch / 2)` WORDs, destination rows use
`screenPixels + x + row * (screenPitch / 2)`, and only nonzero font pixels
overwrite the screen with the converted color. The glyph width advances X
after its rows are processed.

Field identifiers in the include (`format`, `width`, `height`, `lock`,
`unlock`, and `left/top/right/bottom`) are OURS role labels, not claimed source
names. The asm proves the offsets and call shapes stated above; parent should
normalize the expressions to its struct declaration. The font table roles and
the name `con_DrawTextLine` follow the parent-provided prototype, not recovered
original identifiers.

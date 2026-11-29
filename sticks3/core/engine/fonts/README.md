# Latin-1 fonts

The fonts of a stick whose language pack says `"fonts": "latin1"` (`../fonts.h`): the same faces as the English
stick's, with every letter from U+0020 to U+00FF (á, é, ñ, ¿, ¡, à, ò…). English sticks don't build them.

| File | From | Licence |
|---|---|---|
| `FreeSans7pt8b.h`, `FreeSans9pt8b.h`, `FreeSansBold9pt8b.h`, `FreeSansBold12pt8b.h` | GNU FreeFont 20120503 (`FreeSans.ttf`, `FreeSansBold.ttf`), converted with Adafruit GFX's `fontconvert` for code points 32–255 | GNU GPL v3 or later, with the font exception (below) |
| `u8g2_5x8_tf.h` | u8g2's `u8g2_font_5x8_tf` (X11 misc-fixed 5x8) | public domain |

GNU FreeFont is © Free Software Foundation and its contributors. Its font exception: "As a special exception, if
you create a document which uses this font, and embed this font or unaltered portions of this font into the
document, this font does not by itself cause the resulting document to be covered by the GNU General Public
License. This exception does not however invalidate any other reasons why the document might be covered by the GNU
General Public License." The firmware embeds these fonts as data under that exception, as M5GFX's own
`FreeSans*7b` fonts (from the same source) do. Source: https://ftp.gnu.org/gnu/freefont/freefont-ttf-20120503.zip. The GNU GPL v3 is in
[COPYING-FreeFont.txt](COPYING-FreeFont.txt).

To regenerate one: build `fontconvert` from Adafruit-GFX-Library (`fontconvert/fontconvert.c` with
`src/gfxfont.h`, against FreeType), then `fontconvert FreeSans.ttf 7 32 255 > FreeSans7pt8b.h`.

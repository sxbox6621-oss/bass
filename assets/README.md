# Original instrument imagery

These five transparent PNGs were produced for this project using the built-in OpenAI image-generation tool, then resized for inclusion in the Windows DLL as native resources. They are photorealistic generated product imagery, not copied commercial plug-in artwork or photographs of any named manufacturer. The visuals are selected by string count and model family; the twelve DSP models remain separate. No image or network access is needed at runtime.

| File | Visual family |
| --- | --- |
| [classic.png](classic.png) | Four-string electric bass, cherry-brown sunburst, chrome hardware, fretted rosewood neck |
| [five.png](five.png) | Five-string custom walnut bass with twin black pickups |
| [six.png](six.png) | Six-string figured amber maple bass, six adjustable saddles and dark fingerboard |
| [fretless.png](fretless.png) | Four-string wine-red fretless with smooth ebony fingerboard |
| [upright.png](upright.png) | Varnished wooden acoustic double bass with wooden bridge, f holes and carved scroll |

## Generation prompt set

All five prompts requested an original, unbranded, full-length, isolated bass instrument oriented horizontally with its body on the left and headstock on the right. They requested straight-on product photography, the actual number of strings and corresponding bridge/tuners, soft studio lighting, realistic wood grain, nickel and chrome hardware, and a genuinely transparent alpha background. No commercial logos, watermarks, UI, stands, people or copied artwork.

- Classic: “Real boutique custom shop instrument with a unique graceful offset asymmetrical double-cutaway body, dark rich cherry-brown translucent tobacco sunburst figured alder wood under glossy lacquer, black pickguard, two black/chrome magnet pickups, precisely four parallel realistic metal bass strings ... nickel individually adjustable bridge saddles, three knurled chrome knobs, rosewood fingerboard ... four real chrome tuning machines.”
- Five: “Five-string modern custom electric bass. Sleek asymmetric sculpted natural satin walnut body, matte black twin soapbar pickups, dark ebony fingerboard, FIVE clearly countable parallel steel strings, five individual bridge saddles and five nickel tuning machines; original distinctive design, charcoal hardware.”
- Six: “Six-string extended-range modern custom electric bass, flamed amber maple top with rich dark edge, contrasting black hardware, wide dark ebony fingerboard, SIX clearly countable parallel metal strings, six individual adjustable bridge saddles and six tuning machines, two black soapbar pickups. Original distinctive design.”
- Fretless: “Four-string fretless electric bass guitar, beautiful dark wine-red lacquered wood sculpted organic offset custom body, two discreet dark pickups, smooth unfretted ebony fingerboard with restrained side inlays and NO frets, exactly four metal strings, four saddles and four chrome tuners.”
- Upright: “Real acoustic double bass, four thick strings total, curved full-size reddish brown figured wood body, authentic violin f holes, carved ebony fingerboard, wooden bridge, tailpiece, tuning peg box and curl, no bow ... shown full length laid horizontally on side ... rich aged varnish, detailed real instrument craftsmanship and realistic fine highlights.”

The images have transparent backgrounds preserved and are embedded into the plug-in with `src/BassAssets.rc.in`.

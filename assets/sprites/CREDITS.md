# Sprite asset credits

The two included PNGs are cropped, resized, and assembled from source images using nearest-neighbour scaling. Both source packs include CC0 license notices.

| Output file | Source image(s) | Author | License | Source URL |
| --- | --- | --- | --- | --- |
| `planet_distant_sheet.png` | Kenney Planets `Planets/planet02.png`, `Planets/planet08.png` | Kenney (Kenney Vleugels) | CC0 1.0 Universal; included `License.txt` | https://kenney.nl/assets/planets |
| `falling_flame.png` | Space Shooter Remastered `PNG/Effects/fire00.png` | Kenney (Kenney Vleugels) | CC0 1.0 Universal; included `license.txt` | https://kenney.nl/assets/space-shooter-remastered |

## Skipped files

These files are intentionally absent because the inspected licensed packs did not contain suitable source art. The game's existing loader warns when they are missing and keeps its vector fallback active.

| File | Reason skipped |
| --- | --- |
| `planet_large.png` | The verified planet pack has ringless planet sprites; no suitable ringed gas giant was found. |
| `runner_sheet.png` | The inspected character packs did not provide six side-view poses facing right. |
| `rift_warden.png` | No suitable glowing armored orb guardian was found. |
| `drone_sheet.png` | No suitable matching drone and wisp pair was found; available space-shooter ships use a top-down view. |
| `terrain_tiles.png` | No inspected pack provided four suitable opaque, seamless space-platform tiles. |


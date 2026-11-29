# Olivetti 640x400 monochrome and 16 color DEB/EGC patch for Simcity (1989)

Play SimCity (1989) DOS 1.10 or 1.12 in high-resolution Olivetti monochrome or 16-colour graphics. The city window gains three 16-pixel tile rows over the original 640×350 EGA layout. 

Both the monochrome and 16-colour renderers were tested on a physical Olivetti M28 with an 8 MHz 286. On the M28, the performance is noticable better compared to the 640x200 CGA and 640x350 EGA renders running on the same machine.

Limitations! This patch has not yet been tested on Olivetti compatible hardware, nor on a real M24.

### Olivetti DEB/EGC · 16 colours

![SimCity’s Detroit scenario in 16 colours, showing the city map and construction toolbar](screenshots/detroit-colour.png)

### Olivetti monochrome · 1 bit

![The same Detroit city view in monochrome, with buildings, roads and water drawn in black-and-white patterns](screenshots/detroit-mono.png)


## What you need

| Mode | Hardware and files |
| --- | --- |
| Monochrome | An Olivetti M24, M28 or compatible machine with BIOS video mode 40h. Use the game’s MONO and CEGA assets. |
| 16-colour | An Olivetti DEB/EGC board, its resident `DEBDRIVE` driver, the game’s CEGA graphics, and a supported `EGA.CPI` from your DOS installation (installer will check PATH). |

DOS 3.1 or later and a complete installation of SimCity 1.10 or 1.12. 

## Install and play

1. Start with a clean copy of the installed game. Extract `INSTALL.EXE` into the game directory.
2. Only applicable for colour; supply a supported `EGA.CPI`. Setup searches the DOS `PATH` first, then checks the current game directory and finally looks beside `INSTALL.EXE`. If it still needs the file, enter either its directory (for example `C:\DOS`) or its full filename when prompted.
3. From the game directory, run `INSTALL.EXE`. The optional `/C` check reads the inputs without writing any files.

After a successful installation, type `SIMCITY` to play. Setup selects Olivetti monochrome when both renderers are installed, or the installed renderer for a single-mode setup. You can change the selection later in `SETTINGS`. The original video choices remain available in `SETTINGS`.

Setup selects the 8086/8088 or 286-and-later colour build for the machine running it. Use `INSTALL /MONO` for monochrome alone, or `INSTALL /COLOUR` for colour alone.

Installing both modes adds six files beside the game: `SIMCITY.COM`, `SETTINGS.COM`, `SCEGC.EXE`, `SCEGC.CFG`, `SCMONO.EXE` and `SCMONO.CFG`. A single-mode install adds the two front ends and the selected renderer's `.EXE` and `.CFG`. 

## Conventional memory

Both patched renderers need more conventional memory than the original game due to performance optimizations. The colour renderer also keeps a tile cache in conventional RAM as the cache cannot fit in video RAM as it does in the EGA version.  The table gives the **extra memory reserved at startup** for the renderer.

| English game | Monochrome | 16-colour, M24 (8086/8088) | 16-colour, M28 (286+) |
| --- | ---: | ---: | ---: |
| 1.10 | 10,352 bytes | 40,288 bytes | 38,464 bytes |
| 1.12 | 11,216 bytes | 40,560 bytes | 38,736 bytes |

The 1.12 Detroit scenario used about 571 KiB. The free space needed depends on the renderer and what you load. If a scenario reports `FATAL error: could not allocate buffer` then you need more free conventional memory.

## Mnochrome title and scenario artwork

Some game disks omit the dedicated monochrome title and scenario-selection pictures. The patch checks each file separately when the screen opens.

| Screen | Dedicated monochrome | Fallback |
| --- | --- | --- |
| Title menu | `MONO\MONONTRO.PPF` | `CEGA\CEGANTRO.PPF` |
| Scenario selection | `MONO\MONOSCEN.PPF` | `CEGA\CEGASCEN.PPF` |

If you have the dedicated files, put them in the game’s `MONO` directory. When one is missing, the mono renderer converts its CEGA counterpart to monochrome as the game draws that screen. 

## Input and rendering changes

- **Olivetti keyboard mouse.** With the Olivetti keyboard mouse driver (only tested 1.2d), moving to a screen edge and then choosing a tool could leave SimCity acting as though the mouse button was held down. Included is a fix that recognises the active AT&T Mouse 6300 release 1.00 and Olivetti/Logitech R1.20 keyboard handlers and keeps mouse-packet bytes out of the game’s keyboard decoder. Run `INSTALL /MOUSE` from the game directory to check whether your loaded driver matches.
- **Scrolling and construction.** The renderers optimize map tile drawing and scrolling. The monochrome build uses a contrasting placement outline so roads and zones remain visible over trees.
- **Sprites and menus.** The renderers reduce redraw flicker for moving objects and the mouse cursor. Menu, dialog and overview drawing also have optimized paths. 

## Credits

This patch was developed with help from OpenAI Codex.

## License

The original code for the Olivetti renderers and DOS patching tools is licensed under the GNU General Public License, version 2 only (`GPL-2.0-only`). SimCity, its artwork, the DOS fonts and the Olivetti board driver retain their respective licenses. [Read the GNU GPL version 2](https://www.gnu.org/licenses/old-licenses/gpl-2.0.html).

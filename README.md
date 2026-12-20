# ValanWM XVII

**A lightweight X11 window manager inspired by simplicity, efficiency and Nordic aesthetics.**

ValanWM is an independent window manager derived from Fluxbox, which itself originated from Blackbox.

The project combines traditional X11 window management with a distinctive visual identity, adaptive desktop components and low resource consumption.

![Valan and Rafn](data/backgrounds/Valan_och_Rafn.png)

## Features

- Adaptive golden honeycomb for minimized windows.
- Live window title tooltips.
- Interactive workspace triangles.
- Rounded external window tabs and rainbow indicators.
- Dynamic multi-monitor toolbar placement.
- Automatic toolbar fallback and restoration when monitors are disabled or enabled.
- Horizontal and vertical window arrangement.
- Golden analog clock.
- Swedish calendar with name days, holidays, lunar phases and personal notes.
- NetworkManager integration.
- PulseAudio-compatible volume and output controls.
- XDG application menu.
- Adaptive quick help in Swedish and English.
- Support for both modern and older computers.

## Christmas Release 2026

**Version:** 17.0~alpha1.7-6

Supported Debian packages:

| Distribution | Architecture |
|---|---|
| Debian 13 Trixie | amd64 |
| Debian 12 Bookworm | i386 |

ValanWM is currently alpha software. Feedback and bug reports are welcome.

## Installation

Download the appropriate Debian package from the GitHub Releases section.

```bash
sudo apt install ./valanwm_17.0~alpha1.7-6_amd64.deb
```

For 32-bit Debian Bookworm:

```bash
sudo apt install ./valanwm_17.0~alpha1.7-6_i386.deb
```

Select ValanWM in your display manager or start it using `startvalanwm` from an appropriate X11 session.

## Philosophy

Simplicity without unnecessary limitations.

ValanWM aims to remain lightweight, responsive and understandable while adapting to the resources and display configuration available on each computer.

## License

The source code is distributed under the MIT (Expat) license.

Bundled artwork and themes have separate license terms, documented in `COPYING`, `LICENSES/` and `debian/copyright`.

## Acknowledgements

ValanWM builds upon the work of the Blackbox and Fluxbox teams and their contributors.

Special thanks to everyone who has contributed to the development of lightweight X11 window managers.

- [Fluxbox](https://fluxbox.org/)
- [Fluxbox source code](https://github.com/fluxbox/fluxbox)

See `AUTHORS` for historical contributor information.

---

**Mira · Sela · Sira**

Love · Peace · Star
# Astrographer

Plan tonight's astrophotography in one glance: will it be clear, where is the
Moon, how dark is the site, and which deep-sky objects are worth your time,
from anywhere on Earth.

A native app for [Omarchy](https://omarchy.org), built with C++ and Qt Quick, one small binary, the Omarchy theme, and an Arch package.

![Tonight from the Pic du Midi observatory, France](docs/overview.png)

## Features

### Tonight's weather, scored for imaging

- A 0–100 clear-sky score for the dark hours, with a verdict and the best
  three-hour window.
- Hour by hour, with cloud indicator split into high, mid and low layers. Thin high
  cloud costs far less than low cloud.
- Coldest temperature, humidity, wind and dew risk.

### The Moon

- The phase as it looks, how much is lit and its age.
- Rise, culmination and set, with tonight's arc across the sky.
- The next new and full moons, apogee and perigee.

### The twenty best targets

The deep-sky objects most worth imaging tonight, ranked on the sky map.
Bigger, brighter and higher objects rank first. Nebulae and galaxies come
before clusters, and moonlight nearby pulls an object's rank down.

Hover a marker for its card: magnitude, size, position, when it peaks, hours
above 30°, distance from the Moon, and a picture and summary from Wikipedia.
Click to open the article.

![A target's card, from Charvonnex in the French Alps](docs/card.png)

### A sky map you can zoom into

- Scroll to zoom and drag to move. Fainter stars, names, an altitude grid and
  about 650 more nebulae, galaxies and clusters fade in as you zoom.
- In daylight it shows the sky at dusk. ← and → step through the night.

![Zoomed in over Lyon: Ursa Major, Cassiopeia and Perseus](docs/zoom.png)

### How dark the site is

The Bortle class sits beside your location in the title bar.
Hover it for the zone and the zenith brightness.

It comes from David Lorenz's 2025 World Atlas of artificial sky brightness,
which estimates the sky straight up, from 75° N to 65° S.

### Any place on Earth

**Set location** opens a world map: search for a site, or click where you
observe, then **Use this location**.

Switch on **Light pollution** (or press B) to see the atlas over the map in
its Bortle colours, and find a darker site nearby. The first time, the atlas
is prepared for the map in a few seconds; the switch is remembered.

Everything is worked out again for that place, south of the equator too, and
times follow its clock. When it keeps a different time from your computer the
header says so ("Darwin time UTC+9:30"), so you can plan a trip from home.

![Finding Machu Picchu on the map](docs/location.jpg)

![The southern sky from Uluru, Australia, on Darwin time](docs/southern.png)

### Fits any window

Below about 1000 pixels wide, as in a tiled window, the sky map moves under
the two information panels and the page scrolls. On a narrow screen the panels stack.
While the page scrolls, Ctrl + scroll zooms the map.

### In your language

Follows Omarchy's language setting (Setup › Language), live: English,
French, German, Spanish, Italian, Portuguese (Portugal and Brazil), Dutch,
Catalan, Irish, Danish, Swedish, Norwegian, Finnish, Icelandic, Estonian,
Latvian, Lithuanian, Polish, Czech, Slovak, Slovenian, Croatian, Serbian,
Bulgarian, Romanian, Hungarian, Greek, Russian, Ukrainian, Chinese
(Simplified and Traditional), Japanese and Korean. Dates and numbers follow
the language too.

<img src="docs/tiled.png" alt="A tiled window in French, at Machu Picchu, with the Bortle card open" width="380">

## Compatible systems

| System | Status |
|---|---|
| **Omarchy** (Arch Linux + Hyprland) | Made for it and tested on it, tiled or floating. Follows the theme's accent colour, window rounding and language live. |
| Other Arch-based distributions | Works. Installs the same way. Without Omarchy's theme it uses its default yellow accent. |
| Other Linux distributions | Should build and run with Qt 6.5 or newer (developed with Qt 6.12, tested on Wayland). The install script uses Arch's `makepkg`, so run the built binary directly or package it yourself. |
| macOS, Windows | Not supported. |

It looks best with Omarchy's fonts, Adwaita Sans and JetBrainsMono Nerd Font
(`adwaita-fonts`, `ttf-jetbrains-mono-nerd`). Chinese, Japanese and Korean
need a CJK font such as `noto-fonts-cjk`.

## Install

From OmaStore, Omarchy's app store: search for Astrographer, or open
`omastore://becomm/Omarchy-astrographer`. It needs the Qt 6 packages
`qt6-base`, `qt6-declarative` and `qt6-wayland`, which Omarchy has.

Or build it yourself, on Omarchy or another Arch-based system:

```sh
sudo pacman -S --needed git base-devel qt6-base qt6-declarative qt6-wayland zlib
git clone https://github.com/becomm/Omarchy-astrographer.git ~/Work/astrographer
cd ~/Work/astrographer
bin/install
```

`bin/install` builds the app, packages it with `makepkg` and installs it (it
asks for your password, so run it in a terminal). Astrographer then appears in
the app launcher (Super + Space) and removes like any other package.

On other Linux distributions, install Qt 6 (base, declarative, wayland) and a
C++ compiler, then run `bin/build` and start `build/astrographer`.

### Update

```sh
cd ~/Work/astrographer
git pull
bin/install
```

Your location and the downloaded catalogs are kept.

### Uninstall

```sh
sudo pacman -R astrographer
rm -rf ~/.config/astrographer ~/.cache/astrographer   # optional: settings and caches
```

## Use

Start **Astrographer** from the app launcher, or run `astrographer`.

1. The first time, the world map opens: find your site, then press
   **Use this location**.
2. The Tonight and Moon panels say whether tonight is worth it, and when.
3. Hover the numbered markers to compare targets; zoom in to find them.

Change the place any time with **Set location** or `S`. The forecast refreshes
itself every 30 minutes, and the sky map follows the clock.

| Key     | Action                                |
|---------|---------------------------------------|
| S       | Set the location on the map           |
| Space   | Refresh the forecast                  |
| ← / →   | Move the sky map by 30 minutes        |
| 0       | Set the sky map back to now           |
| + / −   | Zoom the sky map (or Ctrl + scroll when the page scrolls) |
| R       | Show the whole sky again              |
| C       | Show or hide constellation lines      |
| L       | Show or hide labels on the sky map    |
| ?       | Show all shortcuts                    |
| Q       | Quit                                  |

## External services

No account, API key, analytics or telemetry, and no guessing where your
computer is: the only location used is the one you pick. The services below
need the internet. Each request names the app in its User-Agent, and each
service sees your IP address, as with any web request.

| Service | Used for | What it receives | When |
|---|---|---|---|
| [Open-Meteo](https://open-meteo.com) (`api.open-meteo.com`) | Hourly forecast and the place's time zone | The chosen place's coordinates, rounded to about 100 m | At start, every 30 minutes, on Space and when the place changes |
| [OpenStreetMap Nominatim](https://nominatim.org) (`nominatim.openstreetmap.org`) | Searching for places, and naming the town under the pin | What you type in the search field; the pin's coordinates, rounded to about 100 m | Only while setting the location |
| [OpenStreetMap tiles](https://www.openstreetmap.org) (`tile.openstreetmap.org`) | The world map in **Set location** | Which map tiles to draw, so the area you look at | Only while the map is open; tiles are cached |
| [Wikipedia](https://en.wikipedia.org) (`en.wikipedia.org`, `upload.wikimedia.org`) | Each target's picture and description | The names of tonight's targets | At start, for targets not looked up before |
| [David Lorenz's light pollution atlas](https://djlorenz.github.io/astronomy/lp/) (`djlorenz.github.io`) | The Bortle class of the place | Nothing beyond the download request (13 MB) | Once, the first time a place is set |
| [GitHub](https://github.com) (`raw.githubusercontent.com`) and [jsDelivr](https://www.jsdelivr.com) (`cdn.jsdelivr.net`) | Downloading the star and deep-sky catalogs | Nothing beyond the download request | At first start, then every 90 days |

Offline, the app still opens with a small built-in catalog and the cached map
tiles; only the forecast needs the network.

## Data and credits

- Forecast: [Open-Meteo](https://open-meteo.com) (CC BY 4.0).
- Deep-sky objects: [OpenNGC](https://github.com/mattiaverga/OpenNGC)
  (CC BY-SA 4.0), kept to the 650 or so worth a camera. A small built-in list
  corrects sizes and names for the best-known targets (IC 1396 spans almost
  three degrees, not OpenNGC's 14′ core).
- Stars and constellation figures:
  [d3-celestial](https://github.com/ofrohn/d3-celestial) (BSD 3-Clause).
- Light pollution: [World Atlas of artificial night sky brightness, 2025](https://djlorenz.github.io/astronomy/lp/)
  by David Lorenz, from Earth Observation Group VIIRS 2025 annual data. The
  Bortle class is the usual SQM band that holds the zone.
- Map and place names: © [OpenStreetMap](https://www.openstreetmap.org/copyright)
  contributors (ODbL).
- Pictures and descriptions: [Wikipedia](https://en.wikipedia.org), each
  under its own licence; the card links to the article.
- Positions use low-precision series from Meeus' *Astronomical Algorithms*.
  Rise and set times are accurate to about a minute, which is enough for
  planning.

## Files

| Path | What |
|---|---|
| `~/.config/astrographer/location` | The chosen place, as `latitude longitude name`. It can be edited by hand, for example `44.12 6.01 Dark site`. |
| `~/.cache/astrographer/catalog/` | The downloaded catalogs (about 5 MB) |
| `~/.cache/astrographer/images/`, `objects.json` | Wikipedia pictures and descriptions |
| `~/.cache/astrographer/tiles/` | Map tiles (up to 200 MB) |
| `~/.cache/astrographer/timezone.json` | The place's time zone |
| `~/.cache/astrographer/lightpollution/` | The light pollution atlas (13 MB) and the last place's zone |

## Development

```sh
bin/build        # build/astrographer
bin/test         # astronomy, scoring, catalog, light pollution and translation tests, offscreen
bin/install      # build, package with makepkg and install
bin/screenshots  # render the pictures in docs/ offscreen, with live data
```

Translations live in `src/i18n/<language>.json`, one per Omarchy language
code. A test checks that every catalog has every string, with the same
placeholders.

## License

MIT. See [LICENSE](LICENSE).

The theme and translator code is adapted from
[Omacut](https://github.com/omacom/omacut), copyright (c) David Heinemeier
Hansson.

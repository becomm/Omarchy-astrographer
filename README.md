# Astrographer

Tonight's sky at a glance, for planning an astrophotography session: will it
be clear, where is the Moon, what's overhead, and which deep-sky objects are
most worth the camera tonight, from wherever you observe.

A native desktop app for [Omarchy](https://omarchy.org), built the way
Omarchy's own apps are: C++ and Qt Quick, one small binary, following the
Omarchy theme, installed as an Arch package.

![Tonight's dashboard at Pic du Midi](docs/overview.png)

## Features

### Tonight's weather, scored for imaging

A 0–100 clear-sky index for the dark hours, its verdict and the best
three-hour window, hour by hour. Cloud is split into low, mid and high layers,
since thin high cloud costs far less than low cloud. It also shows the coldest
temperature, humidity, wind and dew risk.

### The Moon

The phase drawn as it looks, the illuminated percentage and age, and the
rise, culmination and set times for tonight's pass. An arc draws that pass
across the sky. Also lists the next new and full moons, apogee and perigee.

### The best targets tonight, with a card for each

The ten deep-sky objects most worth imaging tonight from where you are,
numbered on the sky map. Bigger and brighter objects rank higher, nebulae and
galaxies rank above clusters, objects that stay high for hours rank above ones
that skim the horizon, and moonlight near an object pulls it down. Hover a
marker for its card: magnitude, size, where it is now, when it's highest, how
long it stays above 30°, its distance from the Moon, and a picture and the
opening lines from Wikipedia. Click the marker to open the article.

![Hovering a target shows its card](docs/card.png)

### A sky map you can zoom into

The sky above you fills the panel: the point overhead in the middle and the
horizon at the edge of the disc, north up and east to the left, as seen lying
on your back with your head to the north. The whole-sky view stays quiet:
bright stars, faint constellation lines, the Moon and the ten targets.

Scroll to zoom and drag to move. As you zoom in, fainter stars (to magnitude
5), star and constellation names, an altitude grid, and then the rest of the
catalog (about 650 nebulae, galaxies and clusters, with their NGC, IC or
Messier numbers) fade in. In daylight the map shows the sky as it will look at
dusk; ← and → step it through the night.

![Zoomed in on Cassiopeia, Cepheus and Cygnus](docs/zoom.png)

### Any place on Earth

**Set location** opens a world map. Search for a town or a site, or zoom in
and click where you observe from, then **Use this location**. Everything is
worked out again for that place, south of the equator as much as north, and
all times are shown on that place's clock. When the place keeps a different
time from your computer, the header says so ("Windhoek time UTC+2"), so you
can plan a trip to a dark site from home.

![Picking a site on the map](docs/location.jpg)

![The southern sky from Gamsberg, Namibia, on Windhoek time](docs/southern.png)

## Compatible systems

| System | Status |
|---|---|
| **Omarchy** (Arch Linux + Hyprland) | Made for it and tested on it. Follows the theme's accent colour and window rounding live, and Omarchy's language setting (English and French). |
| Other Arch-based distributions | Works. Installs the same way. Without Omarchy's theme it uses its default yellow accent. |
| Other Linux distributions | Should build and run with Qt 6.5 or newer (developed with Qt 6.12, tested on Wayland). The install script uses Arch's `makepkg`, so run the built binary directly or package it yourself. |
| macOS, Windows | Not supported. |

It looks best with the fonts Omarchy ships, Adwaita Sans and JetBrainsMono
Nerd Font (`adwaita-fonts` and `ttf-jetbrains-mono-nerd` on Arch); other
systems fall back to their default fonts.

## Install

On Omarchy or another Arch-based system:

```sh
sudo pacman -S --needed git base-devel qt6-base qt6-declarative qt6-wayland
git clone https://github.com/becomm/Omarchy-astrographer.git ~/Work/astrographer
cd ~/Work/astrographer
bin/install
```

`bin/install` builds the app, packages it with `makepkg` and installs the
package (it asks for your password), so Astrographer appears in the app
launcher (Super + Space on Omarchy) and can be removed like any other package.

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

1. The first time, the world map opens: search for your town or observing
   site, or zoom in and click on it, then press **Use this location**.
2. Read the left column for whether tonight is worth it and when: the score,
   the best window, cloud by layer and hour, and the Moon.
3. Hover the numbered markers on the sky map to compare tonight's targets;
   zoom in to find your way around them.

Change the place any time with **Set location** or `S`. The forecast refreshes
itself every 30 minutes, and the sky map follows the clock.

| Key     | Action                                |
|---------|---------------------------------------|
| S       | Set the location on the map           |
| Space   | Refresh the forecast                  |
| ← / →   | Move the sky map by 30 minutes        |
| 0       | Set the sky map back to now           |
| + / −   | Zoom the sky map                      |
| R       | Show the whole sky again              |
| C       | Show or hide constellation lines      |
| L       | Show or hide labels on the sky map    |
| ?       | Show all shortcuts                    |
| Q       | Quit                                  |

## External services

Astrographer has no account, API key, analytics or telemetry, and never tries
to find where your computer is: the only location it uses is the one you pick
on the map. It does need the internet for the services below. Every request
names the app and this repository in its User-Agent, and, as with any web
request, each service sees your IP address.

| Service | Used for | What it receives | When |
|---|---|---|---|
| [Open-Meteo](https://open-meteo.com) (`api.open-meteo.com`) | Hourly forecast and the place's time zone | The chosen place's coordinates, rounded to about 100 m | At start, every 30 minutes, on Space and when the place changes |
| [OpenStreetMap Nominatim](https://nominatim.org) (`nominatim.openstreetmap.org`) | Searching for places, and naming the town under the pin | What you type in the search field; the pin's coordinates, rounded to about 100 m | Only while setting the location |
| [OpenStreetMap tiles](https://www.openstreetmap.org) (`tile.openstreetmap.org`) | The world map in **Set location** | Which map tiles to draw, so the area you look at | Only while the map is open; tiles are cached |
| [Wikipedia](https://en.wikipedia.org) (`en.wikipedia.org`, `upload.wikimedia.org`) | Each target's picture and description | The names of tonight's targets | At start, for targets not looked up before |
| [GitHub](https://github.com) (`raw.githubusercontent.com`) and [jsDelivr](https://www.jsdelivr.com) (`cdn.jsdelivr.net`) | Downloading the star and deep-sky catalogs | Nothing beyond the download request | At first start, then every 90 days |

Without a network the app still opens, with a small built-in catalog until the
full one has been downloaded and the map tiles it has cached; the forecast
needs the network.

## Data and credits

- Forecast: [Open-Meteo](https://open-meteo.com) (CC BY 4.0).
- Deep-sky objects: [OpenNGC](https://github.com/mattiaverga/OpenNGC)
  (CC BY-SA 4.0), kept to the 650 or so worth a camera. A small built-in list
  corrects sizes and names for the best-known targets (IC 1396 spans almost
  three degrees, not OpenNGC's 14′ core).
- Stars and constellation figures:
  [d3-celestial](https://github.com/ofrohn/d3-celestial) (BSD 3-Clause).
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

## Development

```sh
bin/build      # build/astrographer
bin/test       # astronomy, scoring, catalog and translation tests, offscreen
bin/install    # build, package with makepkg and install
```

Translations live in `src/i18n/<language>.json`; a test checks that every
string in the interface has one.

## License

MIT. See [LICENSE](LICENSE).

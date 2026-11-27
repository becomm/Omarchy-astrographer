# Astrographer

![Astrographer](docs/screenshot.png)

Tonight's sky at a glance, for planning an astrophotography session:

- **Tonight**: a 0–100 clear-sky index for the dark hours, its verdict, the
  best three-hour window, the index hour by hour, and cloud split into low,
  mid and high layers. Also shows the coldest temperature, humidity, wind and
  dew risk. The forecast comes from [Open-Meteo](https://open-meteo.com).
- **Moon**: the phase drawn as it looks, the illuminated percentage and age,
  and the rise, culmination and set times for tonight's pass. An arc draws that
  pass across the sky against the celestial equator. The equator's height
  depends on the latitude, and the Moon rides above or below it by its
  declination, which follows its 5.1° orbital tilt. Also lists the next new
  and full moons, apogee and perigee.
- **Sky now**: a polar chart centred on Polaris (or the south celestial pole),
  with the zenith up. It shows the main constellations, bright stars, the
  horizon, the Moon and the top targets. In daylight it shows tonight's sky as
  it will look at dusk.
- **Top 10 targets**: deep-sky objects ranked for tonight from here. Bigger and
  brighter objects rank higher, nebulae and galaxies rank above clusters, and
  objects that stay high for hours rank above ones that skim the horizon.
  Moonlight near an object at its best time pulls it down.

## Location

Astrographer looks for the location in this order:

1. `~/.config/astrographer/location` if it exists. Write `latitude longitude
   [name]` in it, for example `44.12 6.01 Dark site`. Use this to plan for a
   site other than where you are.
2. The system position service (geoclue) when it is installed.
3. The computer's public network address, looked up through ipapi.co, then
   ipwho.is.

The last location found is cached so the window fills in immediately at the
next start.

## Shortcuts

| Key     | Action                                |
|---------|---------------------------------------|
| Space   | Refresh the location and the forecast |
| ← / →   | Move the sky map by 30 minutes        |
| 0       | Set the sky map back to now           |
| C       | Show or hide constellation lines      |
| L       | Show or hide labels on the sky map    |
| ?       | Show all shortcuts                    |
| Q       | Quit                                  |

## Build

```sh
bin/build      # build/astrographer
bin/test       # astronomy, scoring and translation tests, offscreen
bin/install    # makepkg -fsi, adds it to the app launcher
```

Positions use low-precision series from Meeus' *Astronomical Algorithms*. Rise
and set times are accurate to about a minute, which is enough for planning.

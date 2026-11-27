#pragma once

// Low-precision positional astronomy, good to about a minute of time for rise
// and set and a few arcminutes of position: plenty for planning a night out,
// and with no data files to ship.

#include <QDateTime>
#include <functional>

namespace Astro {

constexpr double Pi = 3.14159265358979323846;
constexpr double Deg = Pi / 180.0;

struct Equatorial {
    double ra = 0;   // degrees, equinox of date
    double dec = 0;  // degrees
    double distance = 0; // km (Moon) or AU (Sun)
    double eclipticLon = 0; // degrees
    double eclipticLat = 0; // degrees
};

struct Horizontal {
    double alt = 0; // degrees
    double az = 0;  // degrees, from north through east
};

struct Observer {
    double lat = 0; // degrees, north positive
    double lon = 0; // degrees, east positive
};

double julianDay(const QDateTime &time);
QDateTime fromJulianDay(double jd);
double normalize(double degrees); // into [0, 360)

// Local sidereal time in degrees.
double localSiderealTime(double jd, double lon);

Equatorial sun(double jd);
Equatorial moon(double jd);

// Moves a J2000 catalog position to the equinox of the given date.
Equatorial precess(double ra2000, double dec2000, double jd);

Horizontal toHorizontal(double ra, double dec, double jd, const Observer &observer);

// The Moon is close enough that where you stand on Earth moves it by up to a
// degree; this shifts its altitude from the Earth's centre to the observer.
Horizontal moonTopocentric(double jd, const Observer &observer);

// Angular separation between two equatorial positions, degrees.
double separation(double ra1, double dec1, double ra2, double dec2);

struct Illumination {
    double fraction = 0; // 0..1 lit
    double age = 0;      // days since new moon
    bool waxing = true;
    double elongation = 0; // degrees, Sun to Moon along the ecliptic
};
Illumination moonIllumination(double jd);

// Finds the first time in [start, end] where f crosses the threshold in the
// requested direction, or a negative number when it doesn't.
double findCrossing(const std::function<double(double)> &f, double threshold, double start, double end,
                    bool rising, double stepDays = 10.0 / 1440.0);

// Time of the highest value of f in [start, end].
double findMaximum(const std::function<double(double)> &f, double start, double end,
                   double stepDays = 10.0 / 1440.0);

} // namespace Astro

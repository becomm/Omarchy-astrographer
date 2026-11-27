#include "astro.h"

#include <QTimeZone>
#include <algorithm>
#include <cmath>

namespace Astro {

namespace {

double sind(double d) { return std::sin(d * Deg); }
double cosd(double d) { return std::cos(d * Deg); }

void eclipticToEquatorial(double lon, double lat, double obliquity, double &ra, double &dec) {
    const double x = cosd(lat) * cosd(lon);
    const double y = cosd(obliquity) * cosd(lat) * sind(lon) - sind(obliquity) * sind(lat);
    const double z = sind(obliquity) * cosd(lat) * sind(lon) + cosd(obliquity) * sind(lat);
    ra = normalize(std::atan2(y, x) / Deg);
    dec = std::asin(z) / Deg;
}

double obliquity(double jd) { return 23.4392911 - 0.0130042 * (jd - 2451545.0) / 36525.0; }

// The largest periodic terms of Meeus, Astronomical Algorithms, table 47.A:
// multiples of D, M, M', F, then longitude (1e-6 deg) and distance (1e-3 km).
struct LonTerm { int d, m, mp, f; double l, r; };
constexpr LonTerm LonTerms[] = {
    {0, 0, 1, 0, 6288774, -20905355}, {2, 0, -1, 0, 1274027, -3699111}, {2, 0, 0, 0, 658314, -2955968},
    {0, 0, 2, 0, 213618, -569925},    {0, 1, 0, 0, -185116, 48888},     {0, 0, 0, 2, -114332, -3149},
    {2, 0, -2, 0, 58793, 246158},     {2, -1, -1, 0, 57066, -152138},   {2, 0, 1, 0, 53322, -170733},
    {2, -1, 0, 0, 45758, -204586},    {0, 1, -1, 0, -40923, -129620},   {1, 0, 0, 0, -34720, 108743},
    {0, 1, 1, 0, -30383, 104755},     {2, 0, 0, -2, 15327, 10321},      {0, 0, 1, 2, -12528, 0},
    {0, 0, 1, -2, 10980, 79661},      {4, 0, -1, 0, 10675, -34782},     {0, 0, 3, 0, 10034, -23210},
    {4, 0, -2, 0, 8548, -21636},      {2, 1, -1, 0, -7888, 24208},      {2, 1, 0, 0, -6766, 30824},
    {1, 0, -1, 0, -5163, -8379},      {1, 1, 0, 0, 4987, -16675},       {2, -1, 1, 0, 4036, -12831},
};

// Table 47.B, latitude in 1e-6 deg.
struct LatTerm { int d, m, mp, f; double b; };
constexpr LatTerm LatTerms[] = {
    {0, 0, 0, 1, 5128122}, {0, 0, 1, 1, 280602}, {0, 0, 1, -1, 277693}, {2, 0, 0, -1, 173237},
    {2, 0, -1, 1, 55413},  {2, 0, -1, -1, 46271}, {2, 0, 0, 1, 32573},  {0, 0, 2, 1, 17198},
    {2, 0, 1, -1, 9266},   {0, 0, 2, -1, 8822},   {2, -1, 0, -1, 8216}, {2, 0, -2, -1, 4324},
    {2, 0, 1, 1, 4200},
};

} // namespace

double normalize(double degrees) {
    double d = std::fmod(degrees, 360.0);
    return d < 0 ? d + 360.0 : d;
}

double julianDay(const QDateTime &time) { return time.toMSecsSinceEpoch() / 86400000.0 + 2440587.5; }

QDateTime fromJulianDay(double jd) {
    return QDateTime::fromMSecsSinceEpoch(qint64(std::llround((jd - 2440587.5) * 86400000.0)), QTimeZone::UTC);
}

double localSiderealTime(double jd, double lon) {
    const double d = jd - 2451545.0, t = d / 36525.0;
    return normalize(280.46061837 + 360.98564736629 * d + 0.000387933 * t * t + lon);
}

Equatorial sun(double jd) {
    const double n = jd - 2451545.0;
    const double l = normalize(280.460 + 0.9856474 * n);
    const double g = normalize(357.528 + 0.9856003 * n);
    const double lambda = l + 1.915 * sind(g) + 0.020 * sind(2 * g);
    Equatorial e;
    e.eclipticLon = normalize(lambda);
    e.distance = 1.00014 - 0.01671 * cosd(g) - 0.00014 * cosd(2 * g);
    eclipticToEquatorial(lambda, 0, obliquity(jd), e.ra, e.dec);
    return e;
}

Equatorial moon(double jd) {
    const double t = (jd - 2451545.0) / 36525.0;
    const double lp = normalize(218.3164477 + 481267.88123421 * t);
    const double d = normalize(297.8501921 + 445267.1114034 * t);
    const double m = normalize(357.5291092 + 35999.0502909 * t);
    const double mp = normalize(134.9633964 + 477198.8675055 * t);
    const double f = normalize(93.2720950 + 483202.0175233 * t);
    const double e = 1 - 0.002516 * t;

    double sl = 0, sr = 0, sb = 0;
    for (const auto &term : LonTerms) {
        const double arg = term.d * d + term.m * m + term.mp * mp + term.f * f;
        const double scale = term.m == 0 ? 1.0 : (std::abs(term.m) == 1 ? e : e * e);
        sl += term.l * scale * sind(arg);
        sr += term.r * scale * cosd(arg);
    }
    for (const auto &term : LatTerms) {
        const double arg = term.d * d + term.m * m + term.mp * mp + term.f * f;
        const double scale = term.m == 0 ? 1.0 : e;
        sb += term.b * scale * sind(arg);
    }

    Equatorial out;
    out.eclipticLon = normalize(lp + sl / 1e6);
    out.eclipticLat = sb / 1e6;
    out.distance = 385000.56 + sr / 1000.0;
    eclipticToEquatorial(out.eclipticLon, out.eclipticLat, obliquity(jd), out.ra, out.dec);
    return out;
}

Equatorial precess(double ra2000, double dec2000, double jd) {
    const double t = (jd - 2451545.0) / 36525.0;
    const double zeta = (2306.2181 * t + 0.30188 * t * t) / 3600.0;
    const double z = (2306.2181 * t + 1.09468 * t * t) / 3600.0;
    const double theta = (2004.3109 * t - 0.42665 * t * t) / 3600.0;
    const double a = cosd(dec2000) * sind(ra2000 + zeta);
    const double b = cosd(theta) * cosd(dec2000) * cosd(ra2000 + zeta) - sind(theta) * sind(dec2000);
    const double c = sind(theta) * cosd(dec2000) * cosd(ra2000 + zeta) + cosd(theta) * sind(dec2000);
    Equatorial e;
    e.ra = normalize(std::atan2(a, b) / Deg + z);
    e.dec = std::asin(std::clamp(c, -1.0, 1.0)) / Deg;
    return e;
}

Horizontal toHorizontal(double ra, double dec, double jd, const Observer &o) {
    const double h = localSiderealTime(jd, o.lon) - ra;
    const double sinAlt = sind(o.lat) * sind(dec) + cosd(o.lat) * cosd(dec) * cosd(h);
    Horizontal out;
    out.alt = std::asin(std::clamp(sinAlt, -1.0, 1.0)) / Deg;
    out.az = normalize(std::atan2(-cosd(dec) * sind(h), sind(dec) * cosd(o.lat) - cosd(dec) * cosd(h) * sind(o.lat)) / Deg);
    return out;
}

Horizontal moonTopocentric(double jd, const Observer &o) {
    const Equatorial m = moon(jd);
    Horizontal h = toHorizontal(m.ra, m.dec, jd, o);
    const double parallax = std::asin(6378.14 / m.distance) / Deg;
    h.alt -= parallax * cosd(h.alt);
    return h;
}

double separation(double ra1, double dec1, double ra2, double dec2) {
    const double c = sind(dec1) * sind(dec2) + cosd(dec1) * cosd(dec2) * cosd(ra1 - ra2);
    return std::acos(std::clamp(c, -1.0, 1.0)) / Deg;
}

Illumination moonIllumination(double jd) {
    const Equatorial s = sun(jd), m = moon(jd);
    Illumination out;
    out.elongation = normalize(m.eclipticLon - s.eclipticLon);
    // Phase angle seen from the Moon, nearly the supplement of the elongation.
    const double psi = std::acos(cosd(m.eclipticLat) * cosd(m.eclipticLon - s.eclipticLon)) / Deg;
    const double i = std::atan2(s.distance * 149597870.7 * sind(psi),
                                m.distance - s.distance * 149597870.7 * cosd(psi)) / Deg;
    out.fraction = (1 + cosd(i)) / 2;
    out.waxing = out.elongation < 180;
    out.age = out.elongation / 360.0 * 29.530588853;
    return out;
}

double findCrossing(const std::function<double(double)> &f, double threshold, double start, double end,
                    bool rising, double step) {
    double t0 = start, v0 = f(start) - threshold;
    for (double t1 = start + step; t0 < end; t1 += step) {
        t1 = std::min(t1, end);
        const double v1 = f(t1) - threshold;
        if ((rising && v0 < 0 && v1 >= 0) || (!rising && v0 > 0 && v1 <= 0)) {
            double lo = t0, hi = t1;
            for (int i = 0; i < 30; ++i) {
                const double mid = (lo + hi) / 2, vm = f(mid) - threshold;
                if ((vm < 0) == rising) lo = mid; else hi = mid;
            }
            return (lo + hi) / 2;
        }
        if (t1 >= end) break;
        t0 = t1;
        v0 = v1;
    }
    return -1;
}

double findMaximum(const std::function<double(double)> &f, double start, double end, double step) {
    double best = start, bestValue = f(start);
    for (double t = start + step; t <= end + 1e-9; t += step) {
        const double v = f(std::min(t, end));
        if (v > bestValue) { bestValue = v; best = std::min(t, end); }
    }
    // Golden-section refine around the coarse peak.
    double lo = std::max(start, best - step), hi = std::min(end, best + step);
    for (int i = 0; i < 40; ++i) {
        const double a = hi - (hi - lo) * 0.618034, b = lo + (hi - lo) * 0.618034;
        if (f(a) < f(b)) lo = a; else hi = b;
    }
    return (lo + hi) / 2;
}

} // namespace Astro

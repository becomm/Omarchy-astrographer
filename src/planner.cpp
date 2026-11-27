#include "planner.h"

#include "catalog.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointF>
#include <QSet>
#include <algorithm>
#include <cmath>

using namespace Astro;

namespace Planner {

namespace {

double toMs(double jd) { return jd > 0 ? (jd - 2440587.5) * 86400000.0 : 0; }
double clamp01(double v) { return std::clamp(v, 0.0, 1.0); }

double sunAltitude(double jd, const Observer &o) {
    const Equatorial s = sun(jd);
    return toHorizontal(s.ra, s.dec, jd, o).alt;
}

// The standard altitudes for rise and set: refraction plus the disc's radius.
constexpr double SunHorizon = -0.833;
constexpr double MoonHorizon = -0.833;

// Projects the sky above the observer: the zenith in the middle and the
// horizon on the unit circle, north up and east to the left, as seen lying on
// your back with your head to the north. Stereographic, so constellations
// keep their shapes.
QPointF overhead(const Horizontal &h) {
    const double r = std::tan((90.0 - h.alt) * Deg / 2);
    return {-r * std::sin(h.az * Deg), -r * std::cos(h.az * Deg)};
}

QVariantMap point(const QPointF &p) { return {{"x", p.x()}, {"y", p.y()}}; }

double moonAlt(double jd, const Observer &o) { return moonTopocentric(jd, o).alt; }

} // namespace

Night night(double now, const Observer &o) {
    Night n;
    auto alt = [&](double jd) { return sunAltitude(jd, o); };

    if (alt(now) < SunHorizon) {
        n.sunset = findCrossing(alt, SunHorizon, now - 0.8, now, false);
        // Polar night: no sunset in reach, so treat the next day as the night.
        if (n.sunset < 0) n.sunset = now;
    } else {
        n.sunset = findCrossing(alt, SunHorizon, now, now + 1.0, false);
        if (n.sunset < 0) { n.darkness = "none"; return n; } // midnight sun
    }
    n.sunrise = findCrossing(alt, SunHorizon, n.sunset, n.sunset + 1.0, true);
    if (n.sunrise < 0) n.sunrise = n.sunset + 1.0;

    for (const auto &[depth, name] : {std::pair{-18.0, "astronomical"}, {-12.0, "nautical"}, {-6.0, "civil"}}) {
        const double dusk = alt(n.sunset) < depth ? n.sunset : findCrossing(alt, depth, n.sunset, n.sunrise, false);
        if (dusk < 0) continue;
        double dawn = findCrossing(alt, depth, dusk, n.sunrise, true);
        if (dawn < 0) dawn = n.sunrise;
        n.dusk = dusk;
        n.dawn = dawn;
        n.darkness = name;
        return n;
    }
    n.dusk = n.sunset;
    n.dawn = n.sunrise;
    n.darkness = "none";
    return n;
}

QVariantMap nightReport(const Night &n) {
    return {{"valid", n.valid()}, {"sunset", toMs(n.sunset)}, {"sunrise", toMs(n.sunrise)},
            {"dusk", toMs(n.dusk)}, {"dawn", toMs(n.dawn)}, {"darkness", n.darkness},
            {"darkHours", n.valid() ? (n.dawn - n.dusk) * 24.0 : 0.0}};
}

QVariantMap moonReport(double now, const Observer &o, const Night &n) {
    auto alt = [&](double jd) { return moonAlt(jd, o); };
    const Equatorial m = moon(now);
    const Horizontal here = moonTopocentric(now, o);
    const Illumination light = moonIllumination(now);

    // Culmination nearest the middle of tonight, then the rise before it and
    // the set after it, so all three describe the same pass across the sky.
    const double middle = n.valid() ? (n.sunset + n.sunrise) / 2 : now;
    auto slope = [&](double jd) { return alt(jd + 1.0 / 1440) - alt(jd); };
    double transit = -1, best = 1e9;
    for (double start = middle - 0.6; start < middle + 0.6;) {
        const double t = findCrossing(slope, 0, start, middle + 0.6, false, 20.0 / 1440);
        if (t < 0) break;
        if (std::abs(t - middle) < best) { best = std::abs(t - middle); transit = t; }
        start = t + 0.1;
    }
    if (transit < 0) transit = findMaximum(alt, middle - 0.5, middle + 0.5);

    double rise = -1;
    for (double start = transit - 0.75; start < transit;) {
        const double t = findCrossing(alt, MoonHorizon, start, transit, true);
        if (t < 0) break;
        rise = t;
        start = t + 0.05;
    }
    const double set = findCrossing(alt, MoonHorizon, transit, transit + 0.75, false);

    // The pass drawn as an arc: azimuth against altitude while it's up.
    const double from = rise > 0 ? rise : transit - 0.5, to = set > 0 ? set : transit + 0.5;
    const double centreAz = o.lat >= 0 ? 180 : 0;
    auto x = [&](double az) { return normalize(az - centreAz + 180) / 360.0; };
    QVariantList path;
    for (double t = from; t <= to + 1e-9; t += (to - from) / 60) {
        const Horizontal h = moonTopocentric(t, o);
        path << QVariantMap{{"x", x(h.az)}, {"y", h.alt / 90.0}, {"time", toMs(t)}};
    }

    // The celestial equator's arc for comparison: its height is set by the
    // latitude alone, and the Moon rides above or below it by its declination.
    QVariantList equator;
    for (int i = -90; i <= 90; i += 5) {
        const double h = i; // hour angle in degrees; -90..90 runs from rise to set
        const double sinAlt = std::cos(o.lat * Deg) * std::cos(h * Deg);
        const double a = std::asin(sinAlt) / Deg;
        const double az = std::atan2(-std::sin(h * Deg), -std::sin(o.lat * Deg) * std::cos(h * Deg)) / Deg;
        equator << QVariantMap{{"x", x(az)}, {"y", a / 90.0}};
    }

    // Upcoming principal phases: when the elongation passes 0, 90, 180, 270°.
    auto elongation = [&](double jd) { return moonIllumination(jd).elongation; };
    QVariantList phases;
    for (const auto &[target, key] : {std::pair{0.0, "new"}, {90.0, "first"}, {180.0, "full"}, {270.0, "last"}}) {
        auto f = [&](double jd) { return normalize(elongation(jd) - target + 180) - 180; };
        const double t = findCrossing(f, 0, now, now + 30, true, 0.25);
        if (t > 0) phases << QVariantMap{{"key", key}, {"time", toMs(t)}};
    }
    std::sort(phases.begin(), phases.end(),
              [](const QVariant &a, const QVariant &b) { return a.toMap()["time"].toDouble() < b.toMap()["time"].toDouble(); });

    // Next apogee and perigee from the distance's turning points.
    auto distance = [](double jd) { return moon(jd).distance; };
    auto dSlope = [&](double jd) { return distance(jd + 0.01) - distance(jd); };
    const double apogee = findCrossing(dSlope, 0, now, now + 30, false, 0.25);
    const double perigee = findCrossing(dSlope, 0, now, now + 30, true, 0.25);

    QString phase;
    const double e = light.elongation;
    if (e < 6 || e > 354) phase = "new";
    else if (e < 84) phase = "waxingCrescent";
    else if (e < 96) phase = "firstQuarter";
    else if (e < 174) phase = "waxingGibbous";
    else if (e < 186) phase = "full";
    else if (e < 264) phase = "waningGibbous";
    else if (e < 276) phase = "lastQuarter";
    else phase = "waningCrescent";

    return {
        {"illumination", light.fraction}, {"age", light.age}, {"waxing", light.waxing},
        {"elongation", light.elongation}, {"phase", phase},
        {"altitude", here.alt}, {"azimuth", here.az}, {"up", here.alt > 0},
        {"distance", m.distance}, {"declination", m.dec}, {"eclipticLatitude", m.eclipticLat},
        {"rise", toMs(rise)}, {"transit", toMs(transit)}, {"set", toMs(set)},
        {"transitAltitude", alt(transit)},
        {"now", QVariantMap{{"x", x(here.az)}, {"y", here.alt / 90.0}}},
        {"path", path}, {"equator", equator}, {"phases", phases},
        {"apogee", toMs(apogee)}, {"apogeeDistance", apogee > 0 ? distance(apogee) : 0.0},
        {"perigee", toMs(perigee)}, {"perigeeDistance", perigee > 0 ? distance(perigee) : 0.0},
        {"latitude", o.lat},
    };
}

QVector<Hour> parseForecast(const QByteArray &json, QString *error) {
    QJsonParseError parseError;
    const QJsonObject root = QJsonDocument::fromJson(json, &parseError).object();
    const QJsonObject hourly = root.value("hourly").toObject();
    const QJsonArray times = hourly.value("time").toArray();
    if (times.isEmpty()) {
        if (error) *error = root.value("reason").toString(parseError.errorString());
        return {};
    }
    auto column = [&](const char *name) { return hourly.value(name).toArray(); };
    const QJsonArray cloud = column("cloud_cover"), low = column("cloud_cover_low"), mid = column("cloud_cover_mid"),
                     high = column("cloud_cover_high"), rh = column("relative_humidity_2m"),
                     dew = column("dew_point_2m"), temp = column("temperature_2m"), wind = column("wind_speed_10m"),
                     rain = column("precipitation_probability");
    QVector<Hour> hours;
    for (int i = 0; i < times.size(); ++i) {
        Hour h;
        h.time = qint64(times[i].toDouble());
        h.cloud = cloud[i].toDouble();
        h.low = low[i].toDouble();
        h.mid = mid[i].toDouble();
        h.high = high[i].toDouble();
        h.humidity = rh[i].toDouble();
        h.dewPoint = dew[i].toDouble();
        h.temperature = temp[i].toDouble();
        h.wind = wind[i].toDouble();
        h.precipitation = rain[i].toDouble();
        hours << h;
    }
    return hours;
}

double clearSkyScore(const Hour &h) {
    const double layered = std::min(100.0, h.low + 0.75 * h.mid + 0.4 * h.high);
    double score = 100.0 - (0.5 * h.cloud + 0.5 * layered);
    if (h.humidity > 80) score -= std::min(20.0, h.humidity - 80);
    score -= 0.4 * h.precipitation;
    if (h.wind > 20) score -= 0.8 * (h.wind - 20);
    return std::clamp(score, 0.0, 100.0);
}

QString ratingKey(double s) {
    return s >= 85 ? "excellent" : s >= 70 ? "good" : s >= 50 ? "fair" : s >= 30 ? "poor" : "cloudy";
}

QVariantMap weatherReport(const QVector<Hour> &hours, const Night &n) {
    if (!n.valid() || hours.isEmpty())
        return {{"valid", false}};
    const double from = (n.sunset - 2440587.5) * 86400 - 1800, to = (n.sunrise - 2440587.5) * 86400;
    const double darkFrom = (n.dusk - 2440587.5) * 86400 - 1800, darkTo = (n.dawn - 2440587.5) * 86400;

    QVariantList list;
    QVector<double> darkScores;
    QVector<qint64> darkTimes;
    double tempSum = 0, rhSum = 0, minSpread = 1e9, maxWind = 0, minTemp = 1e9;
    int count = 0;
    for (const auto &h : hours) {
        if (h.time < from || h.time > to) continue;
        const bool dark = h.time >= darkFrom && h.time <= darkTo;
        const double score = clearSkyScore(h);
        list << QVariantMap{{"time", double(h.time) * 1000}, {"cloud", h.cloud}, {"low", h.low}, {"mid", h.mid},
                            {"high", h.high}, {"score", score}, {"dark", dark}, {"temperature", h.temperature},
                            {"humidity", h.humidity}, {"wind", h.wind}};
        if (dark) { darkScores << score; darkTimes << h.time; }
        tempSum += h.temperature;
        rhSum += h.humidity;
        minTemp = std::min(minTemp, h.temperature);
        maxWind = std::max(maxWind, h.wind);
        minSpread = std::min(minSpread, h.temperature - h.dewPoint);
        ++count;
    }
    if (count == 0)
        return {{"valid", false}};
    if (darkScores.isEmpty())
        for (const auto &v : list) { darkScores << v.toMap()["score"].toDouble(); darkTimes << qint64(v.toMap()["time"].toDouble() / 1000); }

    double total = 0;
    for (double s : darkScores) total += s;
    const double score = total / darkScores.size();

    // The best three dark hours in a row, for planning the session.
    const int span = std::min<int>(3, darkScores.size());
    int bestStart = 0;
    double bestMean = -1;
    for (int i = 0; i + span <= darkScores.size(); ++i) {
        double sum = 0;
        for (int j = i; j < i + span; ++j) sum += darkScores[j];
        if (sum / span > bestMean) { bestMean = sum / span; bestStart = i; }
    }

    return {
        {"valid", true}, {"hours", list}, {"score", score}, {"rating", ratingKey(score)},
        {"bestFrom", double(darkTimes[bestStart]) * 1000}, {"bestTo", double(darkTimes[bestStart + span - 1] + 3600) * 1000},
        {"bestScore", bestMean}, {"temperature", tempSum / count}, {"minTemperature", minTemp},
        {"humidity", rhSum / count}, {"wind", maxWind}, {"dewRisk", minSpread < 2.5},
    };
}

QVariantList rankTargets(const Observer &o, const Night &n, int count, const SkyData::Sky &sky) {
    if (!n.valid()) return {};
    const double step = 15.0 / 1440;
    const Illumination light = moonIllumination((n.dusk + n.dawn) / 2);

    struct Scored { QVariantMap map; double score, ra, dec, radius; };
    QVector<Scored> scored;
    for (const auto &d : sky.objects) {
        const Equatorial pos = precess(d.ra, d.dec, (n.dusk + n.dawn) / 2);
        // Skip what never clears 25° without walking the night: the highest
        // any object gets is at the meridian.
        if (90 - std::abs(o.lat - pos.dec) < 25) continue;
        double maxAlt = -90, bestTime = n.dusk, hoursHigh = 0;
        for (double t = n.dusk; t <= n.dawn; t += step) {
            const double a = toHorizontal(pos.ra, pos.dec, t, o).alt;
            if (a > maxAlt) { maxAlt = a; bestTime = t; }
            if (a >= 30) hoursHigh += step * 24;
        }
        if (maxAlt < 25) continue;

        const double bright = clamp01((11.0 - d.mag) / 10.0);
        const double size = clamp01(std::log10(std::max(1.0, d.size)) / std::log10(120.0));
        const double visibility = 0.55 * clamp01(hoursHigh / 6.0) + 0.45 * clamp01((maxAlt - 20) / 60.0);
        const double base = 0.27 * bright + 0.28 * size + 0.20 * Catalog::kindWeight(d.kind) + 0.25 * visibility;

        // Moonlight matters when the Moon is up near the target at its best.
        const Equatorial m = moon(bestTime);
        const double moonUp = moonAlt(bestTime, o) > 0 ? 1 : 0;
        const double sep = separation(pos.ra, pos.dec, m.ra, m.dec);
        const double penalty = moonUp * light.fraction * (Catalog::moonSensitive(d.kind) ? 0.45 : 0.2)
                             * (0.5 + 0.5 * clamp01(1 - sep / 120.0));
        const double score = 100 * base * (1 - penalty);

        scored << Scored{{{"id", d.id}, {"name", d.name}, {"kind", Catalog::kindKey(d.kind)}, {"mag", d.mag},
                          {"size", d.size}, {"maxAltitude", maxAlt}, {"bestTime", toMs(bestTime)},
                          {"hoursHigh", hoursHigh}, {"moonSeparation", sep}, {"score", score},
                          {"ra", pos.ra}, {"dec", pos.dec}},
                         score, pos.ra, pos.dec, std::min(1.0, d.size / 120.0)};
    }
    std::sort(scored.begin(), scored.end(), [](const Scored &a, const Scored &b) { return a.score > b.score; });

    QVariantList out;
    QVector<const Scored *> taken;
    for (const auto &s : scored) {
        if (int(taken.size()) >= count) break;
        const bool inside = std::any_of(taken.begin(), taken.end(), [&](const Scored *t) {
            return separation(s.ra, s.dec, t->ra, t->dec) < std::max(s.radius, t->radius);
        });
        if (inside) continue;
        QVariantMap m = s.map;
        m["rank"] = int(taken.size()) + 1;
        out << m;
        taken << &s;
    }
    return out;
}

QVariantMap skyMap(double now, const Observer &o, const QVariantList &targets, const SkyData::Sky &sky) {
    auto where = [&](double ra2000, double dec2000) {
        const Equatorial pos = precess(ra2000, dec2000, now);
        return toHorizontal(pos.ra, pos.dec, now, o);
    };

    QVariantList stars;
    for (const auto &s : sky.stars) {
        const Horizontal h = where(s.ra, s.dec);
        if (h.alt <= 0) continue;
        const QPointF p = overhead(h);
        stars << QVariantMap{{"x", p.x()}, {"y", p.y()}, {"mag", s.mag}, {"name", s.name}};
    }

    // Constellation figures, segment by segment, kept where at least one end
    // is up (the chart clips at the horizon); the name goes at the middle of
    // the part that's up.
    QVariantList lines, labels;
    for (const auto &c : sky.figures) {
        double sx = 0, sy = 0;
        int members = 0;
        for (const auto &polyline : c.lines) {
            Horizontal previous;
            for (int i = 0; i < polyline.size(); ++i) {
                const Horizontal h = where(polyline[i].x(), polyline[i].y());
                if (i > 0 && (h.alt > 0 || previous.alt > 0) && h.alt > -20 && previous.alt > -20) {
                    const QPointF a = overhead(previous), b = overhead(h);
                    lines << QVariantMap{{"x1", a.x()}, {"y1", a.y()}, {"x2", b.x()}, {"y2", b.y()}};
                }
                if (h.alt > 0) {
                    const QPointF p = overhead(h);
                    sx += p.x();
                    sy += p.y();
                    ++members;
                }
                previous = h;
            }
        }
        if (members) labels << QVariantMap{{"name", c.name}, {"x", sx / members}, {"y", sy / members}};
    }

    // Each marker carries its target's full entry, so hovering it can show
    // everything the ranking knows, plus where it sits at the map's time.
    QSet<QString> ranked;
    QVariantList dsos;
    for (const auto &t : targets) {
        QVariantMap m = t.toMap();
        ranked << m["id"].toString();
        const Horizontal h = toHorizontal(m["ra"].toDouble(), m["dec"].toDouble(), now, o);
        const QPointF p = overhead(h);
        m["x"] = p.x();
        m["y"] = p.y();
        m["up"] = h.alt > 0;
        m["altitude"] = h.alt;
        m["azimuth"] = h.az;
        dsos << m;
    }

    // The rest of the catalog above the horizon, shown once zoomed in.
    QVariantList objects;
    for (const auto &d : sky.objects) {
        if (ranked.contains(d.id)) continue;
        const Horizontal h = where(d.ra, d.dec);
        if (h.alt <= 0) continue;
        const QPointF p = overhead(h);
        objects << QVariantMap{{"x", p.x()}, {"y", p.y()}, {"id", d.id}, {"name", d.name},
                               {"kind", Catalog::kindKey(d.kind)}, {"mag", d.mag}, {"size", d.size}};
    }

    const Horizontal m = moonTopocentric(now, o);
    QVariantMap moonPoint = point(overhead(m));
    moonPoint["up"] = m.alt > 0;

    return {{"stars", stars}, {"lines", lines}, {"labels", labels}, {"targets", dsos}, {"objects", objects},
            {"moon", moonPoint}, {"siderealTime", localSiderealTime(now, o.lon) / 15.0}};
}

} // namespace Planner

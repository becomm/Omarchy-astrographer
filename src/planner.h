#pragma once

// Everything the dashboard shows, worked out from a time and a place. Kept
// free of network and UI so the tests can pin down each piece.

#include <QByteArray>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

#include "astro.h"
#include "skydata.h"

namespace Planner {

// Julian days; dusk and dawn bound the darkest stretch of the night, which is
// astronomical twilight when the Sun gets 18° down and less when it doesn't.
struct Night {
    double sunset = -1, sunrise = -1;
    double dusk = -1, dawn = -1;
    QString darkness; // "astronomical", "nautical", "civil" or "none"
    bool valid() const { return sunset > 0 && sunrise > sunset; }
};

Night night(double jdNow, const Astro::Observer &observer);
QVariantMap nightReport(const Night &night);

QVariantMap moonReport(double jdNow, const Astro::Observer &observer, const Night &night);

struct Hour {
    qint64 time = 0; // seconds since the epoch
    double cloud = 0, low = 0, mid = 0, high = 0;
    double humidity = 0, dewPoint = 0, temperature = 0, wind = 0, precipitation = 0;
};

QVector<Hour> parseForecast(const QByteArray &json, QString *error = nullptr);

// 0..100: how clear one hour is for imaging. Low cloud blocks the most,
// thin high cloud the least; damp air and wind take a little off.
double clearSkyScore(const Hour &hour);
QString ratingKey(double score); // "excellent", "good", "fair", "poor", "cloudy"
QVariantMap weatherReport(const QVector<Hour> &hours, const Night &night);

// The best of the sky's objects for this observer tonight. An object lying
// inside a better-ranked one (M43 in M42) doesn't take a second place.
QVariantList rankTargets(const Astro::Observer &observer, const Night &night, int count = 20,
                         const SkyData::Sky &sky = SkyData::builtin());

// The sky above the observer: stars, figures, targets and the rest of the
// catalog, with the zenith at (0, 0), the horizon on the unit circle, north
// up and east to the left. Only what's above the horizon is listed, except
// the targets, which carry "up".
QVariantMap skyMap(double jdNow, const Astro::Observer &observer, const QVariantList &targets,
                   const SkyData::Sky &sky = SkyData::builtin());

} // namespace Planner

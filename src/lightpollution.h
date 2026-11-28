#pragma once

// How bright the sky is at a place, from David Lorenz's World Atlas of
// artificial night sky brightness (2025 edition, from VIIRS 2025): a
// 16-colour PNG at 1/120° from 75° N to 65° S. Only the one row holding the
// place is decoded, so the 43200 × 16800 picture never sits in memory.

#include <QColor>
#include <QIODevice>
#include <QString>
#include <QVariantMap>

namespace LightPollution {

// Where the atlas comes from, and the file it is kept in.
QString atlasUrl();
QString atlasFile();

// Zones 0, 1a, 1b … 7b: each step of a number is three times the artificial
// light, each letter the square root of three.
struct Zone {
    const char *name;
    QRgb color;
    double darkest;   // zenith brightness, mag/arcsec²
    double brightest; // 0 when open-ended
    int bortle;       // the Bortle class whose SQM range holds the zone
};
const QVector<Zone> &zones();

// The atlas pixel at a place: x and y in a picture `width` pixels wide that
// covers 360° of longitude from 180° W, starting at 75° N. -1, -1 outside it.
QPoint pixelAt(double lat, double lon, int width, int height);

// The colour of one pixel of a palette PNG, decoding rows only down to it.
// Returns false, with a reason, when the file is not one it can read.
bool pixelColor(QIODevice &png, double lat, double lon, QRgb *color, QString *error = nullptr);

// The zone whose colour this is, or -1.
int zoneOf(QRgb color);

// What the header shows: {zone, bortle, darkest, brightest, color}, or
// empty for -1.
QVariantMap report(int zone);

} // namespace LightPollution

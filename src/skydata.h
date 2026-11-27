#pragma once

// The sky the planner works from: stars, constellation figures and deep-sky
// objects over the whole celestial sphere, so an observer anywhere, south of
// the equator as much as north, gets the sky above them.
//
// The full catalogs are downloaded once and kept on disk: OpenNGC for the
// deep-sky objects, d3-celestial's Hipparcos extract for the stars and the 88
// constellation figures. Until they arrive, or with no network at all, the
// small built-in catalog stands in. Kept free of network so tests can parse.

#include <QByteArray>
#include <QHash>
#include <QPointF>
#include <QString>
#include <QVector>

#include "catalog.h"

namespace SkyData {

struct Star {
    double ra = 0;  // degrees, J2000
    double dec = 0; // degrees
    double mag = 0;
    QString name;   // proper name, or empty
};

struct Figure {
    QString name;
    QVector<QVector<QPointF>> lines; // polylines of (ra, dec) in degrees
};

struct Object {
    QString id;   // "M31", "NGC 7000", "IC 434"
    QString name; // common name, or empty
    Catalog::Kind kind = Catalog::Kind::OpenCluster;
    double ra = 0;  // degrees, J2000
    double dec = 0; // degrees
    double mag = 0;
    double size = 0; // major axis, arcminutes
};

struct Sky {
    QVector<Star> stars;
    QVector<Figure> figures;
    QVector<Object> objects;
    bool full = false; // the downloaded catalogs, not the built-in one
};

// Where each catalog file comes from, pinned to a release so its format
// can't shift under the parser.
struct Source {
    const char *file; // name in the cache directory
    const char *url;
};
const QVector<Source> &sources();

const Sky &builtin();

// OpenNGC's semicolon-separated NGC.csv or addendum.csv, kept to the objects
// worth a camera: bright enough, or large diffuse nebulae, or in Messier.
QVector<Object> parseOpenNgc(const QByteArray &csv);
// d3-celestial stars.6.json, with names from starnames.json.
QVector<Star> parseStars(const QByteArray &stars, const QByteArray &names, double faintest);
// d3-celestial constellations.lines.json, named from constellations.json.
QVector<Figure> parseFigures(const QByteArray &lines, const QByteArray &names);

// The built-in entries carry sizes and names measured for imaging (IC 1396
// spans almost three degrees, not OpenNGC's 14′ core), so they win where both
// list an object; any the download lacks are added.
void applyCurated(QVector<Object> &objects);

// Builds the full sky from the cached files, keyed by Source::file; returns
// the built-in sky if any is missing or unreadable.
Sky assemble(const QHash<QString, QByteArray> &files);

} // namespace SkyData

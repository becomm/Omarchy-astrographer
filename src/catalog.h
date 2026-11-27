#pragma once

// The bright stars that draw the main constellations, and a hand-picked list
// of deep-sky objects that reward a camera. Positions are J2000.

#include <QString>
#include <QVector>

namespace Catalog {

struct Star {
    const char *id;   // short key used by the constellation lines
    double ra;        // hours
    double dec;       // degrees
    double mag;
    const char *name; // proper name shown on the map, or empty
};

struct Constellation {
    const char *name;
    QVector<QPair<const char *, const char *>> lines;
};

enum class Kind { EmissionNebula, ReflectionNebula, PlanetaryNebula, SupernovaRemnant, Galaxy, GlobularCluster, OpenCluster };

struct DeepSky {
    const char *id;   // catalog designation
    const char *name; // common name, or empty
    Kind kind;
    double ra;        // hours
    double dec;       // degrees
    double mag;       // integrated visual magnitude
    double size;      // major axis, arcminutes
};

const QVector<Star> &stars();
const QVector<Constellation> &constellations();
const QVector<DeepSky> &deepSky();
const Star *findStar(const char *id);

QString kindKey(Kind kind); // stable key for QML: "emission", "galaxy", ...

// How rewarding each kind is to image: nebulae and galaxies reveal detail a
// camera brings out, open clusters look much the same as through binoculars.
double kindWeight(Kind kind);

// True for faint, diffuse targets that moonlight washes out first.
bool moonSensitive(Kind kind);

} // namespace Catalog

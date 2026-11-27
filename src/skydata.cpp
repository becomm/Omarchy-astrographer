#include "skydata.h"

#include <cmath>

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace SkyData {

namespace {

double normalizeRa(double ra) { return ra < 0 ? ra + 360 : ra; }

// "00:42:44.35" or "-02:27:13.6" to degrees of the unit given.
double sexagesimal(const QString &text, bool *ok) {
    const QStringList parts = text.trimmed().split(':');
    *ok = parts.size() == 3;
    if (!*ok) return 0;
    const bool negative = text.trimmed().startsWith('-');
    const double v = std::abs(parts[0].toDouble()) + parts[1].toDouble() / 60 + parts[2].toDouble() / 3600;
    return negative ? -v : v;
}

// "NGC0224" -> "NGC 224", "IC0434" -> "IC 434", "C009" -> "Caldwell 9",
// "Mel022" -> "Melotte 22": the names Wikipedia and observers use.
QString designation(const QString &name) {
    static const QRegularExpression parts("^([A-Za-z]+)0*(\\d+)$");
    static const QHash<QString, QString> catalogs = {
        {"C", "Caldwell"}, {"Mel", "Melotte"}, {"Cr", "Collinder"}, {"Tr", "Trumpler"}, {"Cl", "Collinder"}};
    const auto m = parts.match(name);
    return m.hasMatch() ? catalogs.value(m.captured(1), m.captured(1)) + ' ' + m.captured(2) : name;
}

// The most telling of an object's common names: "Tarantula Nebula" over
// "30 Dor Cluster".
QString commonName(const QString &names) {
    const QStringList list = names.split(',', Qt::SkipEmptyParts);
    for (const QString &n : list)
        if (n.contains("Nebula") || n.contains("Galaxy") || n.contains("Cloud")) return n.trimmed();
    return list.isEmpty() ? QString() : list.first().trimmed();
}

bool kindOf(const QString &type, Catalog::Kind *kind) {
    using K = Catalog::Kind;
    static const QHash<QString, K> kinds = {
        {"HII", K::EmissionNebula}, {"EmN", K::EmissionNebula}, {"Cl+N", K::EmissionNebula},
        {"Neb", K::EmissionNebula}, {"RfN", K::ReflectionNebula}, {"PN", K::PlanetaryNebula},
        {"SNR", K::SupernovaRemnant}, {"G", K::Galaxy}, {"GCl", K::GlobularCluster}, {"OCl", K::OpenCluster},
    };
    const auto it = kinds.find(type);
    if (it == kinds.end()) return false;
    *kind = *it;
    return true;
}

bool diffuse(Catalog::Kind k) {
    return k == Catalog::Kind::EmissionNebula || k == Catalog::Kind::ReflectionNebula
        || k == Catalog::Kind::SupernovaRemnant;
}

} // namespace

const QVector<Source> &sources() {
    static const QVector<Source> list = {
        {"NGC.csv", "https://raw.githubusercontent.com/mattiaverga/OpenNGC/v20260501/database_files/NGC.csv"},
        {"addendum.csv", "https://raw.githubusercontent.com/mattiaverga/OpenNGC/v20260501/database_files/addendum.csv"},
        {"stars.6.json", "https://cdn.jsdelivr.net/gh/ofrohn/d3-celestial@v0.7.32/data/stars.6.json"},
        {"starnames.json", "https://cdn.jsdelivr.net/gh/ofrohn/d3-celestial@v0.7.32/data/starnames.json"},
        {"constellations.lines.json", "https://cdn.jsdelivr.net/gh/ofrohn/d3-celestial@v0.7.32/data/constellations.lines.json"},
        {"constellations.json", "https://cdn.jsdelivr.net/gh/ofrohn/d3-celestial@v0.7.32/data/constellations.json"},
    };
    return list;
}

const Sky &builtin() {
    static const Sky sky = [] {
        Sky s;
        for (const auto &st : Catalog::stars())
            s.stars << Star{st.ra * 15, st.dec, st.mag, QString::fromUtf8(st.name)};
        for (const auto &c : Catalog::constellations()) {
            Figure f{QString::fromUtf8(c.name), {}};
            for (const auto &[a, b] : c.lines) {
                const auto *sa = Catalog::findStar(a), *sb = Catalog::findStar(b);
                if (sa && sb) f.lines << QVector<QPointF>{{sa->ra * 15, sa->dec}, {sb->ra * 15, sb->dec}};
            }
            s.figures << f;
        }
        for (const auto &d : Catalog::deepSky())
            s.objects << Object{d.id, QString::fromUtf8(d.name), d.kind, d.ra * 15, d.dec, d.mag, d.size};
        return s;
    }();
    return sky;
}

QVector<Object> parseOpenNgc(const QByteArray &csv) {
    QVector<Object> out;
    const QList<QByteArray> rows = csv.split('\n');
    if (rows.isEmpty()) return out;
    const QStringList header = QString::fromUtf8(rows.first()).trimmed().split(';');
    const int name = header.indexOf("Name"), type = header.indexOf("Type"), ra = header.indexOf("RA"),
              dec = header.indexOf("Dec"), major = header.indexOf("MajAx"), bMag = header.indexOf("B-Mag"),
              vMag = header.indexOf("V-Mag"), messier = header.indexOf("M"), common = header.indexOf("Common names");
    if (std::min({name, type, ra, dec, major, bMag, vMag, messier, common}) < 0) return out;

    for (int i = 1; i < rows.size(); ++i) {
        const QStringList f = QString::fromUtf8(rows[i]).split(';');
        if (f.size() <= common) continue;
        Catalog::Kind kind;
        if (!kindOf(f[type], &kind)) continue;
        bool okRa, okDec;
        const double raHours = sexagesimal(f[ra], &okRa), decDeg = sexagesimal(f[dec], &okDec);
        if (!okRa || !okDec) continue;

        bool hasV, hasB;
        const double v = f[vMag].toDouble(&hasV), b = f[bMag].toDouble(&hasB);
        const double size = f[major].toDouble();
        const QString m = f[messier].trimmed();
        // Visual magnitude, unless the blue one says it's brighter: a few V
        // values are plain wrong (NGC 253 at 11). Diffuse nebulae often have
        // no magnitude at all; take them as moderately faint.
        const double mag = hasV && hasB ? std::min(v, b - 0.7) : hasV ? v : hasB ? b - 0.7 : diffuse(kind) ? 8.5 : 99;
        const bool keep = mag <= 9.5 || (diffuse(kind) && size >= 15) || !m.isEmpty();
        if (!keep || mag >= 99) continue;
        // Galaxies known only by an ESO or PGC number that still pass are
        // dwarf spheroidals: big and nominally bright, but too diffuse to
        // show. The Magellanic Clouds come back from the curated list.
        if (kind == Catalog::Kind::Galaxy && m.isEmpty() && !f[name].startsWith("NGC") && !f[name].startsWith("IC"))
            continue;

        out << Object{m.isEmpty() ? designation(f[name]) : "M" + QString::number(m.toInt()), commonName(f[common]),
                      kind, raHours * 15, decDeg, mag, size > 0 ? size : 1};
    }
    return out;
}

QVector<Star> parseStars(const QByteArray &stars, const QByteArray &names, double faintest) {
    const QJsonObject nameMap = QJsonDocument::fromJson(names).object();
    QVector<Star> out;
    for (const auto &v : QJsonDocument::fromJson(stars).object().value("features").toArray()) {
        const QJsonObject f = v.toObject();
        const double mag = f.value("properties").toObject().value("mag").toDouble(99);
        if (mag > faintest) continue;
        const QJsonArray c = f.value("geometry").toObject().value("coordinates").toArray();
        if (c.size() < 2) continue;
        const QString id = QString::number(f.value("id").toInt());
        out << Star{normalizeRa(c[0].toDouble()), c[1].toDouble(), mag,
                    nameMap.value(id).toObject().value("name").toString()};
    }
    return out;
}

QVector<Figure> parseFigures(const QByteArray &lines, const QByteArray &names) {
    QHash<QString, QString> latin;
    for (const auto &v : QJsonDocument::fromJson(names).object().value("features").toArray())
        latin.insert(v.toObject().value("id").toString(),
                     v.toObject().value("properties").toObject().value("name").toString());
    QVector<Figure> out;
    for (const auto &v : QJsonDocument::fromJson(lines).object().value("features").toArray()) {
        const QJsonObject f = v.toObject();
        const QString id = f.value("id").toString();
        Figure figure{latin.value(id, id), {}};
        for (const auto &line : f.value("geometry").toObject().value("coordinates").toArray()) {
            QVector<QPointF> points;
            for (const auto &p : line.toArray())
                points << QPointF(normalizeRa(p.toArray()[0].toDouble()), p.toArray()[1].toDouble());
            if (points.size() >= 2) figure.lines << points;
        }
        if (!figure.lines.isEmpty()) out << figure;
    }
    return out;
}

void applyCurated(QVector<Object> &objects) {
    QHash<QString, int> byId, byName;
    for (int i = 0; i < objects.size(); ++i) {
        byId.insert(objects[i].id, i);
        if (!objects[i].name.isEmpty()) byName.insert(objects[i].name.toLower(), i);
    }
    for (const auto &c : builtin().objects) {
        int i = byId.value(c.id, -1);
        if (i < 0 && !c.name.isEmpty()) i = byName.value(c.name.toLower(), -1);
        if (i < 0) objects << c;
        else objects[i] = c;
    }
}

Sky assemble(const QHash<QString, QByteArray> &files) {
    for (const auto &s : sources())
        if (files.value(s.file).isEmpty()) return builtin();
    Sky sky;
    sky.objects = parseOpenNgc(files.value("NGC.csv")) + parseOpenNgc(files.value("addendum.csv"));
    sky.stars = parseStars(files.value("stars.6.json"), files.value("starnames.json"), 5.0);
    sky.figures = parseFigures(files.value("constellations.lines.json"), files.value("constellations.json"));
    // A truncated or changed file parses to little or nothing; keep to the
    // built-in sky rather than show a half-empty one.
    if (sky.objects.size() < 200 || sky.stars.size() < 500 || sky.figures.size() < 80) return builtin();
    applyCurated(sky.objects);
    sky.full = true;
    return sky;
}

} // namespace SkyData

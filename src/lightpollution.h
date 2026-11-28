#pragma once

// How bright the sky is at a place, from David Lorenz's World Atlas of
// artificial night sky brightness (2025 edition, from VIIRS 2025): a
// 16-colour PNG at 1/120° from 75° N to 65° S. Only the one row holding the
// place is decoded, so the 43200 × 16800 picture never sits in memory.

#include <functional>
#include <memory>

#include <QColor>
#include <QFile>
#include <QImage>
#include <QIODevice>
#include <QString>
#include <QVariantMap>

namespace LightPollution {

// Where the atlas comes from, and the file it is kept in.
QString atlasUrl();
QString atlasFile();
// The atlas recoded for drawing on the location map (ZoneMap).
QString zoneMapFile();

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

// A palette PNG read a row at a time. `header` is called once, before the
// first row; `row` gets each row's palette indices still packed at the
// file's depth, and stops the reading by returning false.
struct Header {
    int width = 0, height = 0, depth = 0;
    QVector<QRgb> palette;
};
bool readRows(QIODevice &png, const std::function<void(const Header &)> &header,
              const std::function<bool(int y, const quint8 *row)> &row, QString *error = nullptr);
// The palette index of pixel x in a packed row.
int indexAt(const quint8 *row, int x, int depth);

// The colour of one pixel of a palette PNG, decoding rows only down to it.
// Returns false, with a reason, when the file is not one it can read.
bool pixelColor(QIODevice &png, double lat, double lon, QRgb *color, QString *error = nullptr);

// The zone whose colour this is, or -1.
int zoneOf(QRgb color);

// What the header shows: {zone, bortle, darkest, brightest, color}, or
// empty for -1.
QVariantMap report(int zone);

// The atlas as zones, ready to be drawn as map tiles: built once from the
// PNG (a few seconds), then opened mapped, so tiles read straight from the
// file. Safe to read from several threads at once.
class ZoneMap {
public:
    static constexpr quint8 NoZone = 255;

    // Recodes the atlas into `path`.
    static bool build(QIODevice &png, const QString &path, QString *error = nullptr);
    // Null, with a reason, when the file is missing or not one it wrote.
    static std::shared_ptr<const ZoneMap> open(const QString &path, QString *error = nullptr);

    int width() const;
    int height() const;
    // The zone at a place at full resolution, or -1.
    int zoneAt(double lat, double lon) const;
    // OpenStreetMap tile z/x/y in the zones' colours, clear where the sky is
    // pristine (zone 0) or outside the atlas.
    QImage tile(int z, int x, int y, int size = 256) const;

private:
    struct Level {
        int factor, width, height;
        quint64 table; // where the row offsets start
    };
    ZoneMap() = default;
    bool row(const Level &level, int y, QByteArray &out) const;

    QFile m_file;
    const uchar *m_data = nullptr;
    qint64 m_size = 0;
    QVector<Level> m_levels; // finest first
};

} // namespace LightPollution

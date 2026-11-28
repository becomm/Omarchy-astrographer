#include "lightpollution.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <QDir>
#include <QFileInfo>
#include <QPoint>
#include <QSaveFile>
#include <QStandardPaths>
#include <QtEndian>

#include <zlib.h>

namespace LightPollution {

QString atlasUrl() { return QStringLiteral("https://djlorenz.github.io/astronomy/lp2025/world2025.png"); }

QString atlasFile() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
           + "/astrographer/lightpollution/world2025.png";
}

QString zoneMapFile() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
           + "/astrographer/lightpollution/world2025.zones";
}

// Colours and ranges from the atlas key (djlorenz.github.io/astronomy/lp/colors.html).
// The Bortle classes are the usual SQM bands, whose edges fall on zone edges:
// 1 darker than 21.99, 2 to 21.89, 3 to 21.69, 4 to 20.49, 5 to 19.50,
// 6 to 18.95, 7 to 18.38, 8 to 17.80, 9 brighter.
const QVector<Zone> &zones() {
    static const QVector<Zone> z{
        {"0", qRgb(0, 0, 0), 22.00, 21.99, 1},
        {"1a", qRgb(34, 34, 34), 21.99, 21.93, 2},
        {"1b", qRgb(66, 66, 66), 21.93, 21.89, 2},
        {"2a", qRgb(20, 47, 114), 21.89, 21.81, 3},
        {"2b", qRgb(33, 84, 216), 21.81, 21.69, 3},
        {"3a", qRgb(15, 87, 20), 21.69, 21.51, 4},
        {"3b", qRgb(31, 161, 42), 21.51, 21.25, 4},
        {"4a", qRgb(110, 100, 30), 21.25, 20.91, 4},
        {"4b", qRgb(184, 166, 37), 20.91, 20.49, 4},
        {"5a", qRgb(191, 100, 30), 20.49, 20.02, 5},
        {"5b", qRgb(253, 150, 80), 20.02, 19.50, 5},
        {"6a", qRgb(251, 90, 73), 19.50, 18.95, 6},
        {"6b", qRgb(251, 153, 138), 18.95, 18.38, 7},
        {"7a", qRgb(160, 160, 160), 18.38, 17.80, 8},
        {"7b", qRgb(242, 242, 242), 17.80, 0, 9},
    };
    return z;
}

int zoneOf(QRgb color) {
    color = qRgb(qRed(color), qGreen(color), qBlue(color));
    const auto &z = zones();
    for (int i = 0; i < z.size(); ++i)
        if (z[i].color == color) return i;
    // The atlas also uses pure white for the brightest city cores.
    if (color == qRgb(255, 255, 255)) return z.size() - 1;
    return -1;
}

QVariantMap report(int zone) {
    if (zone < 0 || zone >= zones().size()) return {};
    const Zone &z = zones()[zone];
    return {{"zone", QString::fromLatin1(z.name)},
            {"bortle", z.bortle},
            {"darkest", z.darkest},
            {"brightest", z.brightest},
            {"color", QColor(z.color).name()}};
}

QPoint pixelAt(double lat, double lon, int width, int height) {
    if (width <= 0 || !std::isfinite(lat) || !std::isfinite(lon)) return {-1, -1};
    const double perDegree = width / 360.0;
    const int y = int(std::floor((75.0 - lat) * perDegree));
    int x = int(std::floor((std::remainder(lon, 360.0) + 180.0) * perDegree));
    if (x >= width) x -= width;
    if (y < 0 || y >= height || x < 0) return {-1, -1};
    return {x, y};
}

namespace {

bool fail(QString *error, const QString &why) {
    if (error) *error = why;
    return false;
}

quint8 paeth(int a, int b, int c) {
    const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    return quint8(pa <= pb && pa <= pc ? a : pb <= pc ? b : c);
}

} // namespace

bool readRows(QIODevice &png, const std::function<void(const Header &)> &header,
              const std::function<bool(int y, const quint8 *row)> &row, QString *error) {
    static const QByteArray signature("\x89PNG\r\n\x1a\n", 8);
    if (png.read(8) != signature) return fail(error, "not a PNG file");

    Header h;
    bool started = false;
    qsizetype stride = 0;
    QByteArray line, prev;
    qsizetype filled = 0; // bytes of `line` decoded so far, filter byte included
    int y = 0;

    z_stream z{};
    if (inflateInit(&z) != Z_OK) return fail(error, "zlib failed to start");
    struct End { z_stream *z; ~End() { inflateEnd(z); } } end{&z};

    for (;;) {
        const QByteArray head = png.read(8);
        if (head.size() < 8) return fail(error, "the file ends early");
        const quint32 length = qFromBigEndian<quint32>(head.constData());
        const QByteArray type = head.mid(4);
        if (length > (1u << 26)) return fail(error, "a chunk is too large");
        const QByteArray data = png.read(length);
        png.read(4); // CRC
        if (data.size() != qsizetype(length)) return fail(error, "the file ends early");

        if (type == "IHDR") {
            if (length < 13) return fail(error, "bad header");
            h.width = int(qFromBigEndian<quint32>(data.constData()));
            h.height = int(qFromBigEndian<quint32>(data.constData() + 4));
            h.depth = quint8(data[8]);
            if (quint8(data[9]) != 3 || quint8(data[12]) != 0 || !(h.depth == 1 || h.depth == 2 || h.depth == 4 || h.depth == 8)
                || h.width <= 0 || h.height <= 0)
                return fail(error, "not a plain palette PNG");
            stride = (qsizetype(h.width) * h.depth + 7) / 8;
            line.resize(stride + 1);
            prev.fill(0, stride);
        } else if (type == "PLTE") {
            for (quint32 i = 0; i + 2 < length; i += 3)
                h.palette << qRgb(quint8(data[i]), quint8(data[i + 1]), quint8(data[i + 2]));
        } else if (type == "IDAT") {
            if (!stride) return fail(error, "image data before the header");
            if (!started) {
                started = true;
                header(h);
            }
            z.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(data.constData()));
            z.avail_in = uInt(data.size());
            while (z.avail_in > 0) {
                z.next_out = reinterpret_cast<Bytef *>(line.data() + filled);
                z.avail_out = uInt(line.size() - filled);
                const int r = inflate(&z, Z_NO_FLUSH);
                if (r != Z_OK && r != Z_STREAM_END) return fail(error, "corrupt image data");
                filled = line.size() - z.avail_out;
                if (filled < line.size()) {
                    if (r == Z_STREAM_END) return fail(error, "the image ends early");
                    continue;
                }
                // A whole row: undo its filter against the row above.
                filled = 0;
                auto *cur = reinterpret_cast<quint8 *>(line.data() + 1);
                const auto *up = reinterpret_cast<const quint8 *>(prev.constData());
                const quint8 filter = quint8(line[0]);
                switch (filter) {
                case 0: break;
                case 1: for (qsizetype i = 1; i < stride; ++i) cur[i] += cur[i - 1]; break;
                case 2: for (qsizetype i = 0; i < stride; ++i) cur[i] += up[i]; break;
                case 3:
                    for (qsizetype i = 0; i < stride; ++i) cur[i] += quint8(((i ? cur[i - 1] : 0) + up[i]) / 2);
                    break;
                case 4:
                    for (qsizetype i = 0; i < stride; ++i)
                        cur[i] += i ? paeth(cur[i - 1], up[i], up[i - 1]) : paeth(0, up[i], 0);
                    break;
                default: return fail(error, "unknown row filter");
                }
                if (!row(y, cur)) return true;
                std::memcpy(prev.data(), cur, size_t(stride));
                if (++y >= h.height) return true;
            }
        } else if (type == "IEND") {
            return fail(error, "the image ends early");
        }
    }
}

int indexAt(const quint8 *row, int x, int depth) {
    const qsizetype bit = qsizetype(x) * depth;
    const int shift = 8 - depth - int(bit % 8);
    return (row[bit / 8] >> shift) & ((1 << depth) - 1);
}

bool pixelColor(QIODevice &png, double lat, double lon, QRgb *color, QString *error) {
    Header h;
    QPoint at(-1, -1);
    bool found = false, outside = false, badIndex = false;
    const bool read = readRows(png, [&](const Header &header) {
        h = header;
        at = pixelAt(lat, lon, h.width, h.height);
        outside = at.x() < 0;
    }, [&](int y, const quint8 *row) {
        if (outside) return false;
        if (y < at.y()) return true;
        const int index = indexAt(row, at.x(), h.depth);
        if (index >= h.palette.size()) badIndex = true;
        else *color = h.palette[index], found = true;
        return false;
    }, error);
    if (!read) return false;
    if (outside) return fail(error, "outside the atlas");
    if (badIndex) return fail(error, "colour outside the palette");
    if (!found) return fail(error, "the image ends early");
    return true;
}

// The zone map: the atlas's zones a byte a pixel, each row deflated on its
// own so a tile inflates only the rows it shows. Two coarser levels, each
// pixel the mean zone of a block, keep the zoomed-out world quick and
// smooth. Everything is little-endian:
//   "AGZM" version levels, then per level: factor width height offset,
//   then per level the row offsets (height + 1, from the file's start) and
//   the rows.
namespace {

constexpr quint32 ZoneMapVersion = 1;
constexpr int Factors[] = {1, 4, 16};

void put32(QByteArray &out, quint32 v) { v = qToLittleEndian(v); out.append(reinterpret_cast<const char *>(&v), 4); }
void put64(QByteArray &out, quint64 v) { v = qToLittleEndian(v); out.append(reinterpret_cast<const char *>(&v), 8); }

QByteArray deflateRow(const quint8 *row, int width) {
    QByteArray out(int(compressBound(uLong(width))), Qt::Uninitialized);
    uLongf size = uLongf(out.size());
    if (compress2(reinterpret_cast<Bytef *>(out.data()), &size, row, uLong(width), Z_BEST_SPEED) != Z_OK) return {};
    out.resize(qsizetype(size));
    return out;
}

} // namespace

bool ZoneMap::build(QIODevice &png, const QString &path, QString *error) {
    struct Level {
        int factor, width = 0, height = 0;
        QVector<QByteArray> rows;
        QVector<quint32> sum, count; // the block row being gathered
    };
    QVector<Level> levels;
    for (int f : Factors) levels.push_back(Level{f, 0, 0, {}, {}, {}});
    Header h;
    QVector<quint8> lut; // palette index → zone, 255 for none
    QVector<quint8> zonesRow;
    bool failed = false;

    const bool read = readRows(png, [&](const Header &header) {
        h = header;
        for (QRgb c : h.palette) {
            const int z = zoneOf(c);
            lut << quint8(z < 0 ? NoZone : z);
        }
        lut.resize(256, NoZone);
        zonesRow.resize(h.width);
        for (Level &l : levels) {
            l.width = h.width / l.factor;
            l.height = h.height / l.factor;
            l.rows.reserve(l.height);
            l.sum.fill(0, l.width);
            l.count.fill(0, l.width);
        }
    }, [&](int y, const quint8 *row) {
        quint8 *zr = zonesRow.data();
        if (h.depth == 8) {
            for (int x = 0; x < h.width; ++x) zr[x] = lut[row[x]];
        } else if (h.depth == 4) {
            for (int x = 0; x + 1 < h.width; x += 2) {
                zr[x] = lut[row[x / 2] >> 4];
                zr[x + 1] = lut[row[x / 2] & 15];
            }
            if (h.width % 2) zr[h.width - 1] = lut[row[h.width / 2] >> 4];
        } else {
            for (int x = 0; x < h.width; ++x) zr[x] = lut[indexAt(row, x, h.depth)];
        }
        for (Level &l : levels) {
            if (l.factor == 1) {
                l.rows << deflateRow(zr, h.width);
                if (l.rows.last().isEmpty()) return !(failed = true);
                continue;
            }
            if (y / l.factor >= l.height) continue;
            quint32 *sum = l.sum.data(), *count = l.count.data();
            for (int bx = 0; bx < l.width; ++bx) {
                const quint8 *block = zr + bx * l.factor;
                quint32 s = 0, c = 0;
                for (int k = 0; k < l.factor; ++k)
                    if (block[k] != NoZone) s += block[k], ++c;
                sum[bx] += s;
                count[bx] += c;
            }
            if (y % l.factor != l.factor - 1) continue;
            QVector<quint8> out(l.width);
            for (int x = 0; x < l.width; ++x)
                out[x] = l.count[x] ? quint8((l.sum[x] + l.count[x] / 2) / l.count[x]) : NoZone;
            l.rows << deflateRow(out.constData(), l.width);
            if (l.rows.last().isEmpty()) return !(failed = true);
            l.sum.fill(0);
            l.count.fill(0);
        }
        return true;
    }, error);
    if (!read) return false;
    if (failed) return fail(error, "zlib failed to compress");
    for (const Level &l : levels)
        if (l.rows.size() != l.height) return fail(error, "the image ends early");

    QByteArray head("AGZM");
    put32(head, ZoneMapVersion);
    put32(head, quint32(levels.size()));
    quint64 offset = quint64(head.size()) + quint64(levels.size()) * 20;
    QVector<quint64> starts;
    for (const Level &l : levels) {
        starts << offset;
        offset += quint64(l.height + 1) * 8;
        for (const QByteArray &r : l.rows) offset += quint64(r.size());
    }
    for (int i = 0; i < levels.size(); ++i) {
        put32(head, quint32(levels[i].factor));
        put32(head, quint32(levels[i].width));
        put32(head, quint32(levels[i].height));
        put64(head, starts[i]);
    }

    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly)) return fail(error, out.errorString());
    out.write(head);
    for (int i = 0; i < levels.size(); ++i) {
        QByteArray table;
        quint64 at = starts[i] + quint64(levels[i].height + 1) * 8;
        for (const QByteArray &r : levels[i].rows) {
            put64(table, at);
            at += quint64(r.size());
        }
        put64(table, at);
        out.write(table);
        for (const QByteArray &r : levels[i].rows) out.write(r);
    }
    if (!out.commit()) return fail(error, out.errorString());
    return true;
}

std::shared_ptr<const ZoneMap> ZoneMap::open(const QString &path, QString *error) {
    auto map = std::shared_ptr<ZoneMap>(new ZoneMap);
    map->m_file.setFileName(path);
    if (!map->m_file.open(QIODevice::ReadOnly)) return fail(error, map->m_file.errorString()), nullptr;
    const qint64 size = map->m_file.size();
    map->m_data = map->m_file.map(0, size);
    map->m_size = size;
    if (!map->m_data || size < 12 || std::memcmp(map->m_data, "AGZM", 4) != 0)
        return fail(error, "not a zone map"), nullptr;
    const auto u32 = [&](qint64 at) { return qFromLittleEndian<quint32>(map->m_data + at); };
    const auto u64 = [&](qint64 at) { return qFromLittleEndian<quint64>(map->m_data + at); };
    if (u32(4) != ZoneMapVersion) return fail(error, "an older zone map"), nullptr;
    const quint32 count = u32(8);
    if (count == 0 || count > 8 || size < 12 + qint64(count) * 20) return fail(error, "bad zone map header"), nullptr;
    for (quint32 i = 0; i < count; ++i) {
        const qint64 at = 12 + qint64(i) * 20;
        Level l{int(u32(at)), int(u32(at + 4)), int(u32(at + 8)), u64(at + 12)};
        if (l.factor <= 0 || l.width <= 0 || l.height <= 0 || l.table + quint64(l.height + 1) * 8 > quint64(size))
            return fail(error, "bad zone map level"), nullptr;
        if (u64(qint64(l.table + quint64(l.height) * 8)) > quint64(size)) return fail(error, "the zone map ends early"), nullptr;
        map->m_levels << l;
    }
    std::sort(map->m_levels.begin(), map->m_levels.end(), [](const Level &a, const Level &b) { return a.factor < b.factor; });
    return map;
}

bool ZoneMap::row(const Level &l, int y, QByteArray &out) const {
    const auto u64 = [&](quint64 at) { return qFromLittleEndian<quint64>(m_data + at); };
    const quint64 from = u64(l.table + quint64(y) * 8), to = u64(l.table + quint64(y + 1) * 8);
    if (from > to || to > quint64(m_size)) return false;
    out.resize(l.width);
    uLongf size = uLongf(l.width);
    return uncompress(reinterpret_cast<Bytef *>(out.data()), &size, m_data + from, uLong(to - from)) == Z_OK
           && size == uLongf(l.width);
}

int ZoneMap::width() const { return m_levels.isEmpty() ? 0 : m_levels.first().width; }
int ZoneMap::height() const { return m_levels.isEmpty() ? 0 : m_levels.first().height; }

int ZoneMap::zoneAt(double lat, double lon) const {
    if (m_levels.isEmpty()) return -1;
    const Level &l = m_levels.first();
    const QPoint p = pixelAt(lat, lon, l.width, l.height);
    QByteArray r;
    if (p.x() < 0 || !row(l, p.y(), r)) return -1;
    const quint8 z = quint8(r[p.x()]);
    return z == NoZone ? -1 : z;
}

// A Web Mercator tile, as OpenStreetMap numbers them, in the zones'
// colours. The darkest zone and the places outside the atlas stay clear, so
// the map shows through where the sky is pristine.
QImage ZoneMap::tile(int z, int tx, int ty, int size) const {
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    if (m_levels.isEmpty() || z < 0 || z > 24 || size <= 0) return image;
    const double n = std::ldexp(1.0, z);
    if (ty < 0 || ty >= n) return image;
    tx = int(((qint64(tx) % qint64(n)) + qint64(n)) % qint64(n));

    // The coarsest level that still has a pixel for every screen pixel.
    const double degreesPerPixel = 360.0 / (n * size);
    const Level *l = &m_levels.first();
    for (const Level &candidate : m_levels) {
        const double degreesPerAtlasPixel = 360.0 / candidate.width;
        if (degreesPerAtlasPixel <= degreesPerPixel) l = &candidate;
    }
    const double perDegree = l->width / 360.0;

    QVector<int> columns(size);
    for (int i = 0; i < size; ++i) {
        const double lon = (tx + (i + 0.5) / size) / n * 360.0 - 180.0;
        columns[i] = std::clamp(int(std::floor((lon + 180.0) * perDegree)), 0, l->width - 1);
    }
    QRgb colors[256];
    std::fill(std::begin(colors), std::end(colors), 0u);
    const auto &zs = zones();
    for (int i = 1; i < zs.size(); ++i) colors[i] = zs[i].color | 0xff000000u;

    QByteArray r;
    int loaded = -1;
    for (int j = 0; j < size; ++j) {
        const double wy = (ty + (j + 0.5) / size) / n;
        const double lat = std::atan(std::sinh(M_PI * (1.0 - 2.0 * wy))) * 180.0 / M_PI;
        const int ay = int(std::floor((75.0 - lat) * perDegree));
        if (ay < 0 || ay >= l->height) continue;
        if (ay != loaded) {
            if (!row(*l, ay, r)) continue;
            loaded = ay;
        }
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(j));
        const auto *zone = reinterpret_cast<const quint8 *>(r.constData());
        for (int i = 0; i < size; ++i) line[i] = colors[zone[columns[i]]];
    }
    return image;
}

} // namespace LightPollution

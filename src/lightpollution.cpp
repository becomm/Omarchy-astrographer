#include "lightpollution.h"

#include <cmath>
#include <cstdlib>

#include <QPoint>
#include <QStandardPaths>
#include <QtEndian>

#include <zlib.h>

namespace LightPollution {

QString atlasUrl() { return QStringLiteral("https://djlorenz.github.io/astronomy/lp2025/world2025.png"); }

QString atlasFile() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
           + "/astrographer/lightpollution/world2025.png";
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

bool pixelColor(QIODevice &png, double lat, double lon, QRgb *color, QString *error) {
    static const QByteArray signature("\x89PNG\r\n\x1a\n", 8);
    if (png.read(8) != signature) return fail(error, "not a PNG file");

    quint32 width = 0, height = 0;
    int depth = 0;
    QVector<QRgb> palette;
    QPoint at;
    qsizetype stride = 0;
    QByteArray row, prev;
    qsizetype filled = 0; // bytes of `row` decoded so far, filter byte included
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
            width = qFromBigEndian<quint32>(data.constData());
            height = qFromBigEndian<quint32>(data.constData() + 4);
            depth = quint8(data[8]);
            if (quint8(data[9]) != 3 || quint8(data[12]) != 0 || !(depth == 1 || depth == 2 || depth == 4 || depth == 8))
                return fail(error, "not a plain palette PNG");
            at = pixelAt(lat, lon, int(width), int(height));
            if (at.x() < 0) return fail(error, "outside the atlas");
            stride = (qsizetype(width) * depth + 7) / 8;
            row.resize(stride + 1);
            prev.fill(0, stride);
        } else if (type == "PLTE") {
            for (quint32 i = 0; i + 2 < length; i += 3)
                palette << qRgb(quint8(data[i]), quint8(data[i + 1]), quint8(data[i + 2]));
        } else if (type == "IDAT") {
            if (!stride) return fail(error, "image data before the header");
            z.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(data.constData()));
            z.avail_in = uInt(data.size());
            while (z.avail_in > 0) {
                z.next_out = reinterpret_cast<Bytef *>(row.data() + filled);
                z.avail_out = uInt(row.size() - filled);
                const int r = inflate(&z, Z_NO_FLUSH);
                if (r != Z_OK && r != Z_STREAM_END) return fail(error, "corrupt image data");
                filled = row.size() - z.avail_out;
                if (filled < row.size()) {
                    if (r == Z_STREAM_END) return fail(error, "the image ends early");
                    continue;
                }
                // A whole row: undo its filter against the row above.
                filled = 0;
                auto *cur = reinterpret_cast<quint8 *>(row.data() + 1);
                const auto *up = reinterpret_cast<const quint8 *>(prev.constData());
                const quint8 filter = quint8(row[0]);
                for (qsizetype i = 0; i < stride; ++i) {
                    const int a = i ? cur[i - 1] : 0, b = up[i], c = i ? up[i - 1] : 0;
                    switch (filter) {
                    case 0: break;
                    case 1: cur[i] += a; break;
                    case 2: cur[i] += b; break;
                    case 3: cur[i] += quint8((a + b) / 2); break;
                    case 4: cur[i] += paeth(a, b, c); break;
                    default: return fail(error, "unknown row filter");
                    }
                }
                if (y == at.y()) {
                    const qsizetype bit = qsizetype(at.x()) * depth;
                    const int shift = 8 - depth - int(bit % 8);
                    const int index = (cur[bit / 8] >> shift) & ((1 << depth) - 1);
                    if (index >= palette.size()) return fail(error, "colour outside the palette");
                    *color = palette[index];
                    return true;
                }
                prev = QByteArray(reinterpret_cast<const char *>(cur), stride);
                if (++y >= int(height)) return fail(error, "the image ends early");
            }
        } else if (type == "IEND") {
            return fail(error, "the image ends early");
        }
    }
}

} // namespace LightPollution

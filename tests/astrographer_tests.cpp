#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QtTest>

#include "astro.h"
#include "catalog.h"
#include "lightpollution.h"
#include "planner.h"
#include "skydata.h"
#include "theme.h"
#include "translator.h"

namespace {

double jd(const char *iso) { return Astro::julianDay(QDateTime::fromString(iso, Qt::ISODate)); }
QDateTime utc(double j) { return Astro::fromJulianDay(j); }
qint64 minutesBetween(double a, double b) { return qint64(std::abs(a - b) * 1440); }

const Astro::Observer Paris{48.8566, 2.3522};

} // namespace

class AstrographerTests : public QObject {
    Q_OBJECT

private slots:
    void julianDayOfJ2000()
    {
        QCOMPARE(jd("2000-01-01T12:00:00Z"), 2451545.0);
        QCOMPARE(utc(2451545.0), QDateTime(QDate(2000, 1, 1), QTime(12, 0), QTimeZone::UTC));
    }

    void sunAtTheSolstice()
    {
        const auto s = Astro::sun(jd("2024-06-20T20:51:00Z"));
        QVERIFY(std::abs(s.dec - 23.44) < 0.05);
    }

    // Paris, midsummer 2024: sunset 21:58 CEST (19:58 UTC), sunrise 05:47 CEST.
    void sunsetAndSunriseInParis()
    {
        const auto n = Planner::night(jd("2024-06-21T12:00:00Z"), Paris);
        QVERIFY(n.valid());
        QVERIFY2(minutesBetween(n.sunset, jd("2024-06-21T19:58:00Z")) <= 3, qPrintable(utc(n.sunset).toString(Qt::ISODate)));
        QVERIFY2(minutesBetween(n.sunrise, jd("2024-06-22T03:47:00Z")) <= 3, qPrintable(utc(n.sunrise).toString(Qt::ISODate)));
        // At 49° N the Sun never gets 18° down at midsummer.
        QCOMPARE(n.darkness, QString("nautical"));
    }

    // New moon 2024-04-08 18:21 UTC (the American eclipse), full 2024-04-23 23:49 UTC.
    void moonPhases()
    {
        const auto newMoon = Astro::moonIllumination(jd("2024-04-08T18:21:00Z"));
        QVERIFY(newMoon.fraction < 0.005);
        const auto full = Astro::moonIllumination(jd("2024-04-23T23:49:00Z"));
        QVERIFY(full.fraction > 0.995);
        QVERIFY(Astro::moonIllumination(jd("2024-04-15T12:00:00Z")).waxing);
        QVERIFY(!Astro::moonIllumination(jd("2024-04-28T12:00:00Z")).waxing);
    }

    // The 2024 lunar standstill era: perigee 2024-04-07 17:50 UTC at 358,850 km.
    void moonDistance()
    {
        QVERIFY(std::abs(Astro::moon(jd("2024-04-07T17:50:00Z")).distance - 358850) < 300);
    }

    // On the day of a full moon the Moon rises around sunset, opposite the
    // Sun, and at the moment found it sits on the horizon.
    void moonriseOnFullMoonDay()
    {
        auto alt = [](double t) { return Astro::moonTopocentric(t, Paris).alt; };
        const double rise = Astro::findCrossing(alt, -0.833, jd("2024-04-23T12:00:00Z"), jd("2024-04-24T00:00:00Z"), true);
        QVERIFY(rise > 0);
        QVERIFY(std::abs(alt(rise) + 0.833) < 0.01);
        const auto n = Planner::night(jd("2024-04-23T12:00:00Z"), Paris);
        QVERIFY2(minutesBetween(rise, n.sunset) <= 60, qPrintable(utc(rise).toString(Qt::ISODate)));
    }

    void polarisSitsAtTheLatitude()
    {
        const double t = jd("2026-11-27T22:00:00Z");
        const auto p = Astro::precess(2.530 * 15, 89.264, t);
        QVERIFY(std::abs(Astro::toHorizontal(p.ra, p.dec, t, Paris).alt - Paris.lat) < 0.8);
    }

    void everyConstellationLineHasItsStars()
    {
        for (const auto &c : Catalog::constellations())
            for (const auto &[a, b] : c.lines) {
                QVERIFY2(Catalog::findStar(a), a);
                QVERIFY2(Catalog::findStar(b), b);
            }
    }

    void clearSkyScore()
    {
        Planner::Hour clear;
        clear.humidity = 50;
        QCOMPARE(Planner::clearSkyScore(clear), 100.0);
        Planner::Hour overcast = clear;
        overcast.cloud = overcast.low = 100;
        QCOMPARE(Planner::clearSkyScore(overcast), 0.0);
        Planner::Hour cirrus = clear;
        cirrus.cloud = cirrus.high = 100;
        Planner::Hour stratus = clear;
        stratus.cloud = stratus.low = 60;
        QVERIFY(Planner::clearSkyScore(cirrus) > 0);
        QCOMPARE(Planner::ratingKey(90), QString("excellent"));
        QCOMPARE(Planner::ratingKey(10), QString("cloudy"));
    }

    void forecastParsesAndScoresTheNight()
    {
        const auto n = Planner::night(jd("2026-01-15T12:00:00Z"), Paris);
        QJsonArray time, cloud, zero, rh;
        for (qint64 t = qint64((n.sunset - 2440587.5) * 86400) / 3600 * 3600 - 7200; t < (n.sunrise - 2440587.5) * 86400 + 7200; t += 3600) {
            time << double(t);
            cloud << 20.0;
            zero << 0.0;
            rh << 60.0;
        }
        const QJsonObject hourly{{"time", time}, {"cloud_cover", cloud}, {"cloud_cover_low", cloud},
                                 {"cloud_cover_mid", zero}, {"cloud_cover_high", zero}, {"relative_humidity_2m", rh},
                                 {"dew_point_2m", zero}, {"temperature_2m", zero}, {"wind_speed_10m", zero},
                                 {"precipitation_probability", zero}};
        const auto hours = Planner::parseForecast(QJsonDocument(QJsonObject{{"hourly", hourly}}).toJson());
        QCOMPARE(hours.size(), time.size());
        const auto report = Planner::weatherReport(hours, n);
        QVERIFY(report["valid"].toBool());
        QCOMPARE(report["score"].toDouble(), 80.0);
        QCOMPARE(report["rating"].toString(), QString("good"));

        QString error;
        QVERIFY(Planner::parseForecast(R"({"error": true, "reason": "Latitude out of range"})", &error).isEmpty());
        QCOMPARE(error, QString("Latitude out of range"));
    }

    // A winter night in Paris: the Pleiades and Andromeda rank, nothing below 25°
    // does, and the list comes back sorted.
    void targetsForAWinterNight()
    {
        const auto n = Planner::night(jd("2026-01-15T12:00:00Z"), Paris);
        const auto targets = Planner::rankTargets(Paris, n, 10);
        QCOMPARE(targets.size(), 10);
        QStringList ids;
        double previous = 1e9;
        for (const auto &t : targets) {
            const auto m = t.toMap();
            ids << m["id"].toString();
            QVERIFY(m["score"].toDouble() <= previous);
            QVERIFY(m["maxAltitude"].toDouble() >= 25);
            previous = m["score"].toDouble();
        }
        QVERIFY2(ids.contains("M45") && ids.contains("M31"), qPrintable(ids.join(',')));
        QVERIFY(!ids.contains("M8")); // the Lagoon is a summer object
        QVERIFY(!ids.contains("LMC"));
    }

    // The downloaded catalogs parse into a whole sky; fixtures copy the real
    // files' formats.
    void openNgcRowsBecomeObjects()
    {
        const QByteArray csv =
            "Name;Type;RA;Dec;Const;MajAx;MinAx;PosAng;B-Mag;V-Mag;J-Mag;H-Mag;K-Mag;SurfBr;Hubble;Pax;Pm-RA;Pm-Dec;"
            "RadVel;Redshift;Cstar U-Mag;Cstar B-Mag;Cstar V-Mag;M;NGC;IC;Cstar Names;Identifiers;Common names;"
            "NED notes;OpenNGC notes;Sources\n"
            "NGC0224;G;00:42:44.35;+41:16:08.6;And;177.83;69.66;35;4.29;3.44;;;;;;;;;;;;;;031;;;;;Andromeda Galaxy;;;\n"
            "NGC2070;HII;05:38:42.36;-69:06:03.2;Dor;16.00;16.00;;5.00;7.25;;;;;;;;;;;;;;;;;;;30 Dor Cluster,Tarantula Nebula;;;\n"
            "IC0001;**;00:08:27.05;+27:43:03.6;Peg;;;;;;;;;;;;;;;;;;;;;;;;;;;\n"
            "NGC9999;G;01:00:00.00;-10:00:00.0;Cet;1.00;;;14.00;13.50;;;;;;;;;;;;;;;;;;;;;;\n";
        const auto objects = SkyData::parseOpenNgc(csv);
        QCOMPARE(objects.size(), 2); // the double star and the faint galaxy are left out
        QCOMPARE(objects[0].id, QString("M31"));
        QCOMPARE(objects[0].kind, Catalog::Kind::Galaxy);
        QVERIFY(std::abs(objects[0].ra - 10.685) < 0.01);
        QCOMPARE(objects[1].id, QString("NGC 2070"));
        QCOMPARE(objects[1].name, QString("Tarantula Nebula"));
        QVERIFY(std::abs(objects[1].dec + 69.10) < 0.01);
    }

    void d3CelestialStarsAndFigures()
    {
        const auto stars = SkyData::parseStars(
            R"({"features":[{"id":11767,"properties":{"mag":1.97},"geometry":{"coordinates":[37.95,89.26]}},
                            {"id":60718,"properties":{"mag":0.77},"geometry":{"coordinates":[-173.11,-63.1]}},
                            {"id":5,"properties":{"mag":5.9},"geometry":{"coordinates":[1,1]}}]})",
            R"({"11767":{"name":"Polaris"},"60718":{"name":"Acrux"}})", 5.0);
        QCOMPARE(stars.size(), 2);
        QCOMPARE(stars[0].name, QString("Polaris"));
        QVERIFY(std::abs(stars[1].ra - 186.89) < 0.01); // RA comes in -180..180
        const auto figures = SkyData::parseFigures(
            R"({"features":[{"id":"Cru","geometry":{"coordinates":[[[-173.1,-63.1],[-172.4,-57.1]]]}}]})",
            R"({"features":[{"id":"Cru","properties":{"name":"Crux"}}]})");
        QCOMPARE(figures.size(), 1);
        QCOMPARE(figures[0].name, QString("Crux"));
        QCOMPARE(figures[0].lines[0].size(), 2);
    }

    // Missing files fall back to the built-in sky rather than an empty one.
    void incompleteDownloadKeepsTheBuiltInSky()
    {
        const auto sky = SkyData::assemble({{"NGC.csv", "Name;Type\n"}});
        QVERIFY(!sky.full);
        QCOMPARE(sky.objects.size(), SkyData::builtin().objects.size());
    }

    // A southern winter night in Sydney ranks southern showpieces, and no
    // northern object that never rises there.
    void targetsForASouthernNight()
    {
        const Astro::Observer sydney{-33.87, 151.21};
        const auto n = Planner::night(jd("2026-07-15T00:00:00Z"), sydney);
        const auto targets = Planner::rankTargets(sydney, n, 10);
        QStringList ids;
        for (const auto &t : targets) ids << t.toMap()["id"].toString();
        QVERIFY2(ids.contains("NGC 5139") || ids.contains("NGC 3372") || ids.contains("M8"), qPrintable(ids.join(',')));
        QVERIFY(!ids.contains("M81") && !ids.contains("NGC 7000"));
    }

    void skyMapPutsTheZenithInTheMiddle()
    {
        // From Paris, Polaris stands due north at the latitude's altitude.
        const auto map = Planner::skyMap(jd("2026-11-27T22:00:00Z"), Paris, {});
        bool found = false;
        for (const auto &s : map["stars"].toList()) {
            const auto m = s.toMap();
            QVERIFY(std::hypot(m["x"].toDouble(), m["y"].toDouble()) <= 1.0);
            if (m["name"] != "Polaris") continue;
            found = true;
            const double r = std::tan((90 - Paris.lat) * M_PI / 360);
            QVERIFY(std::abs(m["x"].toDouble()) < 0.02);
            QVERIFY(std::abs(m["y"].toDouble() + r) < 0.02);
        }
        QVERIFY2(found, "Polaris missing");

        // South of the equator it never rises.
        const auto south = Planner::skyMap(jd("2026-11-27T03:00:00Z"), {-33.44, -70.65}, {});
        for (const auto &s : south["stars"].toList()) QVERIFY(s.toMap()["name"] != "Polaris");
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "fr\n");
        Translator translator(dir.path() + "/language", QFINDTESTDATA("../src/i18n"));
        QCOMPARE(translator.language(), QString("fr"));
        QCOMPARE(translator.translate("Main", "Moon"), QString("Lune"));
        QVERIFY(translator.translate("Main", "Not a string in the app").isNull());
    }

    // Every string the QML asks for has a translation in every catalog, and
    // each keeps its placeholders.
    void everyLanguageCoversEveryString()
    {
        const QRegularExpression call(QStringLiteral("qsTr\\(\"((?:[^\"\\\\]|\\\\.)*)\"\\)"));
        QStringList keys;
        for (const auto &file : QDir(QFINDTESTDATA("../src")).entryInfoList({"*.qml"})) {
            QFile qml(file.absoluteFilePath());
            QVERIFY(qml.open(QIODevice::ReadOnly));
            auto it = call.globalMatch(QString::fromUtf8(qml.readAll()));
            while (it.hasNext()) keys << it.next().captured(1).replace("\\\"", "\"");
        }
        keys.removeDuplicates();
        const QRegularExpression placeholder(QStringLiteral("%\\d"));
        const auto placeholders = [&](const QString &text) {
            QStringList found;
            for (auto it = placeholder.globalMatch(text); it.hasNext();) found << it.next().captured();
            found.sort();
            return found;
        };
        const auto catalogs = QDir(QFINDTESTDATA("../src/i18n")).entryInfoList({"*.json"});
        QVERIFY(catalogs.size() >= 30);
        for (const auto &file : catalogs) {
            QFile catalog(file.absoluteFilePath());
            QVERIFY(catalog.open(QIODevice::ReadOnly));
            const QJsonObject strings = QJsonDocument::fromJson(catalog.readAll()).object();
            QStringList problems;
            for (const auto &key : std::as_const(keys)) {
                const QString value = strings.value(key).toString();
                if (value.isEmpty()) problems << "missing: " + key;
                else if (placeholders(value) != placeholders(key)) problems << "placeholders: " + key;
            }
            QVERIFY2(problems.isEmpty(), qPrintable(file.fileName() + ": " + problems.join(" | ")));
        }
    }

    // Zone edges are the Bortle SQM edges, and every zone has its colour.
    void lightPollutionZonesAndBortle()
    {
        const auto &z = LightPollution::zones();
        QCOMPARE(z.size(), 15);
        QCOMPARE(LightPollution::zoneOf(qRgb(0, 0, 0)), 0);
        QCOMPARE(LightPollution::report(LightPollution::zoneOf(qRgb(31, 161, 42)))["zone"].toString(), QString("3b"));
        QCOMPARE(LightPollution::report(LightPollution::zoneOf(qRgb(31, 161, 42)))["bortle"].toInt(), 4);
        QCOMPARE(LightPollution::report(LightPollution::zoneOf(qRgb(255, 255, 255)))["bortle"].toInt(), 9);
        QCOMPARE(LightPollution::zoneOf(qRgb(1, 2, 3)), -1);
        QVERIFY(LightPollution::report(-1).isEmpty());
        for (int i = 1; i < z.size(); ++i) {
            QCOMPARE(z[i].darkest, z[i - 1].brightest);
            QVERIFY(z[i].bortle >= z[i - 1].bortle);
        }
    }

    void lightPollutionAtlasGeometry()
    {
        QCOMPARE(LightPollution::pixelAt(75, -180, 43200, 16800), QPoint(0, 0));
        QCOMPARE(LightPollution::pixelAt(48.8566, 2.3522, 43200, 16800), QPoint(21882, 3137));
        QCOMPARE(LightPollution::pixelAt(10, 180, 43200, 16800).x(), 0); // wraps to 180° W
        QCOMPARE(LightPollution::pixelAt(76, 0, 43200, 16800), QPoint(-1, -1));
        QCOMPARE(LightPollution::pixelAt(-66, 0, 43200, 16800), QPoint(-1, -1));
    }

    // A noisy palette picture written by Qt reads back pixel for pixel.
    void lightPollutionReadsOneRow()
    {
        QImage image(720, 280, QImage::Format_Indexed8); // 2 pixels a degree
        QVector<QRgb> colors;
        for (const auto &z : LightPollution::zones()) colors << z.color;
        image.setColorTable(colors);
        quint32 seed = 7;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x) {
                seed = seed * 1664525u + 1013904223u;
                image.setPixel(x, y, (y % 3 == 0) ? (x / 40) % 15 : (seed >> 24) % 15);
            }
        QTemporaryDir dir;
        const QString path = dir.filePath("atlas.png");
        QVERIFY(image.save(path, "PNG"));

        const QList<QPair<double, double>> places{{48.85, 2.35}, {-23.3, 16.2}, {74.9, -179.9}, {-64.9, 179.9}, {0, 0}};
        for (const auto &[lat, lon] : places) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadOnly));
            QRgb color = 0;
            QString error;
            QVERIFY2(LightPollution::pixelColor(file, lat, lon, &color, &error), qPrintable(error));
            const QPoint p = LightPollution::pixelAt(lat, lon, 720, 280);
            QCOMPARE(color, image.pixel(p));
        }
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QRgb color = 0;
        QString error;
        QVERIFY(!LightPollution::pixelColor(file, 80, 0, &color, &error));
        QCOMPARE(error, QString("outside the atlas"));
    }

    // The zone map built from a picture gives back its zones, and its tiles
    // paint them where Web Mercator puts them.
    void zoneMapMatchesTheAtlas()
    {
        QImage image(720, 280, QImage::Format_Indexed8); // 2 pixels a degree
        QVector<QRgb> colors;
        for (const auto &z : LightPollution::zones()) colors << z.color;
        image.setColorTable(colors);
        quint32 seed = 11;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x) {
                seed = seed * 1664525u + 1013904223u;
                image.setPixel(x, y, x < 360 ? (seed >> 24) % 15 : 6); // noise west, zone 3b east
            }
        QTemporaryDir dir;
        const QString png = dir.filePath("atlas.png"), zones = dir.filePath("atlas.zones");
        QVERIFY(image.save(png, "PNG"));
        QFile file(png);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QString error;
        QVERIFY2(LightPollution::ZoneMap::build(file, zones, &error), qPrintable(error));
        const auto map = LightPollution::ZoneMap::open(zones, &error);
        QVERIFY2(map, qPrintable(error));
        QCOMPARE(map->width(), 720);
        QCOMPARE(map->height(), 280);
        for (const auto &[lat, lon] : QList<QPair<double, double>>{{48.85, -122.35}, {-23.3, -16.2}, {74.9, -179.9}, {-64.9, -0.1}})
            QCOMPARE(map->zoneAt(lat, lon), LightPollution::zoneOf(image.pixel(LightPollution::pixelAt(lat, lon, 720, 280))));
        QCOMPARE(map->zoneAt(10, 90), 6);
        QCOMPARE(map->zoneAt(80, 0), -1);

        // Tile 2/3/1 lies east of 90° E, from about 67° N to the equator: all 3b.
        const QImage tile = map->tile(2, 3, 1);
        QCOMPARE(tile.size(), QSize(256, 256));
        QCOMPARE(QColor(tile.pixel(128, 200)).rgb() & 0xffffff, qRgb(31, 161, 42) & 0xffffff);
        QCOMPARE(qAlpha(tile.pixel(128, 200)), 255);
        // The tile above it starts north of 75° N, outside the atlas.
        const QImage north = map->tile(2, 3, 0);
        QCOMPARE(qAlpha(north.pixel(128, 0)), 0);
        QCOMPARE(qAlpha(north.pixel(128, 255)), 255);
    }

    // With the real atlas downloaded by the app: a city, a dark site.
    void lightPollutionRealAtlas()
    {
        if (!QFileInfo::exists(LightPollution::atlasFile())) QSKIP("the atlas has not been downloaded");
        const auto zoneAt = [](double lat, double lon) {
            QFile file(LightPollution::atlasFile());
            QRgb color = 0;
            if (!file.open(QIODevice::ReadOnly) || !LightPollution::pixelColor(file, lat, lon, &color)) return QString();
            return LightPollution::report(LightPollution::zoneOf(color)).value("zone").toString();
        };
        QCOMPARE(zoneAt(48.8566, 2.3522), QString("7b"));   // Paris
        QCOMPARE(zoneAt(-23.34, 16.23), QString("0"));      // Gamsberg, Namibia
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(AstrographerTests)
#include "astrographer_tests.moc"

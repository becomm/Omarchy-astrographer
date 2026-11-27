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

    // Every string the QML asks for has a French translation.
    void frenchCoversEveryString()
    {
        QFile catalog(QFINDTESTDATA("../src/i18n/fr.json"));
        QVERIFY(catalog.open(QIODevice::ReadOnly));
        const QJsonObject fr = QJsonDocument::fromJson(catalog.readAll()).object();
        const QRegularExpression call(QStringLiteral("qsTr\\(\"((?:[^\"\\\\]|\\\\.)*)\"\\)"));
        QStringList missing;
        for (const auto &file : QDir(QFINDTESTDATA("../src")).entryInfoList({"*.qml"})) {
            QFile qml(file.absoluteFilePath());
            QVERIFY(qml.open(QIODevice::ReadOnly));
            auto it = call.globalMatch(QString::fromUtf8(qml.readAll()));
            while (it.hasNext()) {
                const QString key = it.next().captured(1).replace("\\\"", "\"");
                if (!fr.contains(key)) missing << key;
            }
        }
        missing.removeDuplicates();
        QVERIFY2(missing.isEmpty(), qPrintable(missing.join(" | ")));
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

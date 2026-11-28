#include "backend.h"
#include "lightpollution.h"

#include <algorithm>
#include <memory>
#include <cmath>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QPointer>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QThreadPool>
#include <QTimeZone>
#include <QUrlQuery>

namespace {

QString cacheDir(const QString &sub) {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/astrographer/" + sub;
}

// A target's picture on disk: its id made safe as a file name, with the
// extension of the image it was downloaded from.
QString imagePath(const QString &id, const QString &url) {
    QString name = id;
    name.replace(QRegularExpression("[^A-Za-z0-9]+"), "_");
    const QString ext = QFileInfo(QUrl(url).path()).suffix().toLower();
    return cacheDir("images/") + name + "." + (ext.isEmpty() || ext.size() > 4 ? "jpg" : ext);
}

// The catalogs are refreshed when this old, in case a pinned source moves.
constexpr qint64 CatalogMaxAgeDays = 90;

QString objectInfoPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/astrographer/objects.json";
}

// The English Wikipedia titles that may hold an object's article: its
// designation first (Messier objects go by "Messier 31"), then its name.
QStringList wikiTitles(const QString &id, const QString &name) {
    QStringList titles;
    static const QRegularExpression messier("^M(\\d+)$");
    const auto m = messier.match(id);
    if (m.hasMatch()) titles << "Messier " + m.captured(1);
    else if (id.contains(' ')) titles << id;
    if (!name.isEmpty() && !name.contains('&')) titles << name;
    return titles;
}

// Plain-text extracts keep the husk of stripped pronunciations, as in
// "The Pleiades ( PLEE-ə-deez, PLAY-), also known as...": drop those.
QString cleanExtract(const QString &text) {
    static const QRegularExpression husk("\\s*\\(\\s[^()]*\\)");
    return QString(text).remove(husk).simplified();
}

QNetworkRequest request(const QUrl &url) {
    QNetworkRequest r(url);
    r.setHeader(QNetworkRequest::UserAgentHeader, "astrographer/0.2 (+https://github.com/becomm/Omarchy-astrographer)");
    r.setTransferTimeout(15000);
    return r;
}

} // namespace

QString Backend::configPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/astrographer/location";
}

Backend::Backend(QObject *parent) : QObject(parent) {
    // The sky turns a quarter degree a minute, so redraw on the minute.
    m_tick.setInterval(60 * 1000);
    connect(&m_tick, &QTimer::timeout, this, &Backend::recompute);
    m_weatherTimer.setInterval(30 * 60 * 1000);
    connect(&m_weatherTimer, &QTimer::timeout, this, &Backend::fetchWeather);
    // The location now comes only from the map; drop what GeoClue or the
    // network address found in earlier versions.
    QFile::remove(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                  + "/astrographer/location.json");
    loadLocation();
    if (QFileInfo::exists(lightMapSettingPath())) setLightMapShown(true);
    QFile zone(timeZonePath());
    if (!m_location.isEmpty() && zone.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(zone.readAll()).object();
        if (o.value("lat").toDouble() == m_location.value("lat").toDouble()
            && o.value("lon").toDouble() == m_location.value("lon").toDouble())
            m_timeZone = o.value("timeZone").toString();
    }
    connect(this, &Backend::placeFound, this, [this](double lat, double lon, const QString &name) {
        if (name.isEmpty() || !m_location.value("name").toString().isEmpty() || lat != m_location.value("lat").toDouble()
            || lon != m_location.value("lon").toDouble())
            return;
        m_location["name"] = name;
        emit locationChanged();
        saveLocation();
    });

    // What Wikipedia said about each target is kept, but a lookup that found
    // no picture is tried again, and a picture missing from disk is fetched
    // again: both happen for tonight's targets at every launch.
    QFile info(objectInfoPath());
    if (info.open(QIODevice::ReadOnly)) {
        const QVariantMap saved = QJsonDocument::fromJson(info.readAll()).object().toVariantMap();
        for (auto it = saved.begin(); it != saved.end(); ++it) {
            QVariantMap entry = it.value().toMap();
            const QString image = entry.value("image").toString();
            if (image.isEmpty()) continue;
            const QString file = imagePath(it.key(), image);
            if (QFileInfo::exists(file)) entry["file"] = QUrl::fromLocalFile(file).toString();
            else entry.remove("file");
            m_objectInfo.insert(it.key(), entry);
        }
    }

    loadCatalog();
    fetchCatalog();
    lookupSkyBrightness();

    m_tick.start();
    m_weatherTimer.start();
    if (!m_location.isEmpty()) {
        recompute();
        fetchWeather();
    }
}

void Backend::refresh() { fetchWeather(); }

void Backend::shiftSky(int minutes) {
    m_skyOffset = std::clamp(m_skyOffset + minutes, -24 * 60, 24 * 60);
    recompute();
}

void Backend::resetSky() {
    m_skyOffset = 0;
    recompute();
}

void Backend::begin() {
    if (m_pending++ == 0) emit busyChanged();
}

void Backend::end() {
    if (m_pending > 0 && --m_pending == 0) emit busyChanged();
}

// The place is the one picked on the map, kept as "latitude longitude name"
// so it can be written by hand too: how to plan for a dark site.
void Backend::loadLocation() {
    QFile file(configPath());
    if (!file.open(QIODevice::ReadOnly)) return;
    const QStringList parts = QString::fromUtf8(file.readAll()).simplified().split(' ');
    bool okLat = false, okLon = false;
    const double lat = parts.value(0).toDouble(&okLat), lon = parts.value(1).toDouble(&okLon);
    if (okLat && okLon && std::abs(lat) <= 90 && std::abs(lon) <= 180) {
        m_location = {{"lat", lat}, {"lon", lon}, {"name", parts.mid(2).join(' ')}};
        return;
    }
    m_locationError = tr("%1 should hold \"latitude longitude [name]\"").arg(configPath());
}

void Backend::setLocation(double lat, double lon, const QString &name) {
    if (std::abs(lat) > 90 || !std::isfinite(lon)) return;
    lon = std::remainder(lon, 360.0);
    m_location = {{"lat", lat}, {"lon", lon}, {"name", name.simplified()}};
    m_locationError.clear();
    emit locationChanged();
    saveLocation();
    // Picked before the town's name came back: name it now.
    if (name.simplified().isEmpty()) lookupPlace(lat, lon);

    // The last place's forecast and time zone say nothing about this one.
    m_hours.clear();
    setTimeZone({});
    m_weatherError.clear();
    m_skyOffset = 0;
    recompute();
    fetchWeather();
    lookupSkyBrightness();
}

// The place's own time zone, so every time shown is the clock there. It comes
// with the forecast, and is kept for the next start.
QString Backend::timeZonePath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/astrographer/timezone.json";
}

void Backend::setTimeZone(const QString &id) {
    if (!id.isEmpty() && !QTimeZone(id.toUtf8()).isValid()) return;
    if (id == m_timeZone) return;
    m_timeZone = id;
    emit timeZoneChanged();
    if (id.isEmpty()) return;
    QDir().mkpath(QFileInfo(timeZonePath()).absolutePath());
    QSaveFile file(timeZonePath());
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(QJsonObject{{"lat", m_location.value("lat").toDouble()},
                                             {"lon", m_location.value("lon").toDouble()},
                                             {"timeZone", id}}).toJson());
        file.commit();
    }
}

int Backend::utcOffset(double msecs) const {
    const QDateTime t = QDateTime::fromMSecsSinceEpoch(qint64(msecs), QTimeZone::UTC);
    if (m_timeZone.isEmpty()) return t.toLocalTime().offsetFromUtc();
    return QTimeZone(m_timeZone.toUtf8()).offsetFromUtc(t);
}

bool Backend::sameTimeAsHere() const {
    if (m_timeZone.isEmpty()) return true;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    return QTimeZone(m_timeZone.toUtf8()).offsetFromUtc(now) == now.toLocalTime().offsetFromUtc();
}

void Backend::saveLocation() {
    QDir().mkpath(QFileInfo(configPath()).absolutePath());
    QSaveFile file(configPath());
    if (!file.open(QIODevice::WriteOnly)) return;
    const QString line = QString("%1 %2 %3")
                             .arg(m_location["lat"].toDouble(), 0, 'f', 5)
                             .arg(m_location["lon"].toDouble(), 0, 'f', 5)
                             .arg(m_location["name"].toString());
    file.write((line.trimmed() + '\n').toUtf8());
    file.commit();
}

namespace {

// "Lake Tekapo, New Zealand" from a Nominatim address.
QString placeName(const QJsonObject &address) {
    QString place;
    for (const char *key : {"city", "town", "village", "hamlet", "municipality", "county", "state"}) {
        place = address.value(key).toString();
        if (!place.isEmpty()) break;
    }
    const QString country = address.value("country").toString();
    return place.isEmpty() ? country : country.isEmpty() ? place : place + ", " + country;
}

QUrl nominatim(const QString &endpoint, const QList<QPair<QString, QString>> &items) {
    QUrl url("https://nominatim.openstreetmap.org/" + endpoint);
    QUrlQuery q;
    q.addQueryItem("format", "jsonv2");
    q.addQueryItem("addressdetails", "1");
    q.addQueryItem("accept-language", QLocale().name().section('_', 0, 0));
    for (const auto &[k, v] : items) q.addQueryItem(k, v);
    url.setQuery(q);
    return url;
}

} // namespace

// Names the town under the pin, through OpenStreetMap (Nominatim).
void Backend::lookupPlace(double lat, double lon) {
    const QUrl url = nominatim("reverse", {{"zoom", "10"},
                                           {"lat", QString::number(lat, 'f', 3)},
                                           {"lon", QString::number(std::remainder(lon, 360.0), 'f', 3)}});
    QNetworkReply *reply = m_network.get(request(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, lat, lon] {
        reply->deleteLater();
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        emit placeFound(lat, lon, reply->error() == QNetworkReply::NoError ? placeName(o.value("address").toObject())
                                                                          : QString());
    });
}

// Places matching what was typed in the map's search field, each with the
// box it covers so the map can frame it.
void Backend::searchPlaces(const QString &query) {
    if (query.trimmed().isEmpty()) return;
    const QUrl url = nominatim("search", {{"q", query.trimmed()}, {"limit", "6"}});
    QNetworkReply *reply = m_network.get(request(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, query] {
        reply->deleteLater();
        QVariantList places;
        for (const auto &v : QJsonDocument::fromJson(reply->readAll()).array()) {
            const QJsonObject o = v.toObject();
            const QJsonArray box = o.value("boundingbox").toArray(); // south, north, west, east, as strings
            QString name = placeName(o.value("address").toObject());
            const QString title = o.value("name").toString();
            if (!title.isEmpty() && !name.startsWith(title)) name = title + (name.isEmpty() ? "" : ", " + name);
            places << QVariantMap{{"lat", o.value("lat").toString().toDouble()},
                                  {"lon", o.value("lon").toString().toDouble()},
                                  {"name", name},
                                  {"detail", o.value("display_name").toString()},
                                  {"south", box.at(0).toString().toDouble()},
                                  {"north", box.at(1).toString().toDouble()},
                                  {"west", box.at(2).toString().toDouble()},
                                  {"east", box.at(3).toString().toDouble()}};
        }
        emit placesFound(query, places,
                         reply->error() == QNetworkReply::NoError ? QString() : reply->errorString());
    });
}
void Backend::fetchWeather() {
    if (m_location.isEmpty()) return;
    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery q;
    q.addQueryItem("latitude", QString::number(m_location["lat"].toDouble(), 'f', 3));
    q.addQueryItem("longitude", QString::number(m_location["lon"].toDouble(), 'f', 3));
    q.addQueryItem("hourly", "cloud_cover,cloud_cover_low,cloud_cover_mid,cloud_cover_high,relative_humidity_2m,"
                             "dew_point_2m,temperature_2m,wind_speed_10m,precipitation_probability");
    q.addQueryItem("timeformat", "unixtime");
    // Times stay Unix timestamps; "auto" adds the place's time zone.
    q.addQueryItem("timezone", "auto");
    q.addQueryItem("past_days", "1");
    q.addQueryItem("forecast_days", "3");
    url.setQuery(q);

    begin();
    QNetworkReply *reply = m_network.get(request(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        end();
        QString error;
        const QByteArray body = reply->readAll();
        const auto hours = Planner::parseForecast(body, &error);
        const QString zone = QJsonDocument::fromJson(body).object().value("timezone").toString();
        if (!zone.isEmpty()) setTimeZone(zone);
        if (reply->error() != QNetworkReply::NoError || hours.isEmpty()) {
            m_weatherError = tr("Forecast unavailable: %1")
                                 .arg(reply->error() != QNetworkReply::NoError ? reply->errorString() : error);
        } else {
            m_hours = hours;
            m_weatherError.clear();
        }
        recompute();
    });
}

void Backend::recompute() {
    if (m_location.isEmpty()) return;
    const Astro::Observer o{m_location["lat"].toDouble(), m_location["lon"].toDouble()};
    const double now = Astro::julianDay(QDateTime::currentDateTimeUtc());

    const Planner::Night n = Planner::night(now, o);
    m_night = Planner::nightReport(n);
    m_moon = Planner::moonReport(now, o, n);
    m_targets = Planner::rankTargets(o, n, 20, m_catalog);
    // In daylight the sky overhead is no use for planning, so the map opens on
    // tonight's first dark sky; at night it follows the clock.
    const bool dark = !n.valid() || (now >= n.dusk && now <= n.dawn);
    const double skyTime = (dark ? now : n.dusk) + m_skyOffset / 1440.0;
    m_sky = Planner::skyMap(skyTime, o, m_targets, m_catalog);
    m_sky["fullCatalog"] = m_catalog.full;
    m_sky["catalogSize"] = int(m_catalog.objects.size());
    m_sky["time"] = (skyTime - 2440587.5) * 86400000.0;
    m_sky["live"] = dark && m_skyOffset == 0;
    m_weather = Planner::weatherReport(m_hours, n);
    m_updatedAt = QDateTime::currentMSecsSinceEpoch();
    emit updated();
    emit weatherChanged();
    fetchObjectInfo();
    fetchImages();
}

// One Wikipedia query covers every target not looked up yet, and the answers
// are kept on disk: the pictures and opening lines don't change.
void Backend::fetchObjectInfo() {
    struct Wanted { QString id; QStringList titles; };
    QVector<Wanted> wanted;
    QStringList titles;
    for (const auto &t : std::as_const(m_targets)) {
        const QVariantMap m = t.toMap();
        const QString id = m["id"].toString();
        if (m_objectInfo.contains(id) || m_infoPending.contains(id)) continue;
        const QStringList candidates = wikiTitles(id, m["name"].toString());
        if (candidates.isEmpty()) continue;
        // The API takes 20 titles a query: the rest go in another.
        if (titles.size() + candidates.size() > 20) break;
        wanted << Wanted{id, candidates};
        titles << candidates;
        m_infoPending.insert(id);
    }
    if (wanted.isEmpty()) return;
    const bool more = std::any_of(m_targets.cbegin(), m_targets.cend(), [this](const QVariant &t) {
        const QString id = t.toMap()["id"].toString();
        return !m_objectInfo.contains(id) && !m_infoPending.contains(id);
    });

    QUrl url("https://en.wikipedia.org/w/api.php");
    QUrlQuery q;
    for (const auto &[key, value] : {std::pair{"action", "query"}, {"format", "json"}, {"formatversion", "2"},
                                    {"redirects", "1"}, {"prop", "pageimages|extracts"}, {"piprop", "thumbnail"},
                                    {"pithumbsize", "640"}, {"pilimit", "20"}, {"exintro", "1"},
                                    {"explaintext", "1"}, {"exsentences", "3"}, {"exlimit", "20"}})
        q.addQueryItem(key, value);
    q.addQueryItem("titles", titles.join('|'));
    url.setQuery(q);

    QNetworkReply *reply = m_network.get(request(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, wanted, more] {
        reply->deleteLater();
        for (const auto &w : wanted) m_infoPending.remove(w.id);
        const QJsonObject query = QJsonDocument::fromJson(reply->readAll()).object().value("query").toObject();
        if (reply->error() != QNetworkReply::NoError || query.isEmpty()) return; // tried again on the next minute

        // Follow "M31" -> "Messier 31" -> "Andromeda Galaxy" to the page.
        QHash<QString, QString> renamed;
        for (const char *key : {"normalized", "redirects"})
            for (const auto &r : query.value(key).toArray())
                renamed.insert(r.toObject().value("from").toString(), r.toObject().value("to").toString());
        QHash<QString, QJsonObject> pages;
        for (const auto &p : query.value("pages").toArray())
            if (!p.toObject().contains("missing")) pages.insert(p.toObject().value("title").toString(), p.toObject());

        for (const auto &w : wanted) {
            QJsonObject best;
            for (QString title : w.titles) {
                for (int hops = 0; hops < 3 && renamed.contains(title); ++hops) title = renamed.value(title);
                const QJsonObject page = pages.value(title);
                if (page.isEmpty()) continue;
                if (best.isEmpty()) best = page;
                if (page.contains("thumbnail")) { best = page; break; }
            }
            const QString title = best.value("title").toString();
            m_objectInfo[w.id] = QVariantMap{
                {"title", title},
                {"image", best.value("thumbnail").toObject().value("source").toString()},
                {"extract", cleanExtract(best.value("extract").toString())},
                {"url", title.isEmpty() ? QString() : "https://en.wikipedia.org/wiki/" + QString(title).replace(' ', '_')},
            };
        }
        emit objectInfoChanged();
        fetchImages();
        if (more) fetchObjectInfo();

        QDir().mkpath(QFileInfo(objectInfoPath()).absolutePath());
        QSaveFile cache(objectInfoPath());
        if (cache.open(QIODevice::WriteOnly)) {
            cache.write(QJsonDocument(QJsonObject::fromVariantMap(m_objectInfo)).toJson(QJsonDocument::Compact));
            cache.commit();
        }
    });
}

// Tonight's targets' pictures are downloaded ahead of the first hover and
// kept on disk, so a card opens with its picture already there. Anything not
// on disk is fetched at launch; a failed download waits ten minutes.
void Backend::fetchImages() {
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    for (const auto &t : std::as_const(m_targets)) {
        const QString id = t.toMap()["id"].toString();
        const QVariantMap info = m_objectInfo.value(id).toMap();
        const QString image = info.value("image").toString();
        if (image.isEmpty() || info.contains("file") || m_imagePending.contains(id)
            || m_imageRetryAt.value(id) > now)
            continue;
        m_imagePending.insert(id);
        QNetworkReply *reply = m_network.get(request(QUrl(image)));
        connect(reply, &QNetworkReply::finished, this, [this, reply, id, image] {
            reply->deleteLater();
            m_imagePending.remove(id);
            const QByteArray data = reply->readAll();
            if (reply->error() != QNetworkReply::NoError || data.isEmpty()) {
                m_imageRetryAt.insert(id, QDateTime::currentSecsSinceEpoch() + 600);
                return;
            }
            const QString path = imagePath(id, image);
            QDir().mkpath(QFileInfo(path).absolutePath());
            QSaveFile file(path);
            if (!file.open(QIODevice::WriteOnly)) return;
            file.write(data);
            if (!file.commit()) return;
            QVariantMap info = m_objectInfo.value(id).toMap();
            info["file"] = QUrl::fromLocalFile(path).toString();
            m_objectInfo[id] = info;
            emit objectInfoChanged();
        });
    }
}

void Backend::loadCatalog() {
    QHash<QString, QByteArray> files;
    for (const auto &source : SkyData::sources()) {
        QFile f(cacheDir("catalog/") + source.file);
        if (f.open(QIODevice::ReadOnly)) files.insert(source.file, f.readAll());
    }
    m_catalog = SkyData::assemble(files);
}

// Downloads whichever catalog file is missing or old, then rebuilds the sky
// from them once all are in. Until then the sky comes from the built-in list.
void Backend::fetchCatalog() {
    QStringList wanted;
    for (const auto &source : SkyData::sources()) {
        const QFileInfo f(cacheDir("catalog/") + source.file);
        if (!f.exists() || f.size() == 0 || f.lastModified().daysTo(QDateTime::currentDateTime()) > CatalogMaxAgeDays
            || !m_catalog.full)
            wanted << source.file;
    }
    if (wanted.isEmpty()) return;

    auto remaining = std::make_shared<int>(int(wanted.size()));
    for (const auto &source : SkyData::sources()) {
        if (!wanted.contains(source.file)) continue;
        begin();
        QNetworkRequest r = request(QUrl(source.url));
        r.setTransferTimeout(60000);
        QNetworkReply *reply = m_network.get(r);
        const QString file = source.file;
        connect(reply, &QNetworkReply::finished, this, [this, reply, file, remaining] {
            reply->deleteLater();
            end();
            const QByteArray data = reply->readAll();
            if (reply->error() == QNetworkReply::NoError && !data.isEmpty()) {
                QDir().mkpath(cacheDir("catalog"));
                QSaveFile out(cacheDir("catalog/") + file);
                if (out.open(QIODevice::WriteOnly)) {
                    out.write(data);
                    out.commit();
                }
            }
            if (--*remaining > 0) return;
            const bool wasFull = m_catalog.full;
            loadCatalog();
            if (m_catalog.full || wasFull) recompute();
        });
    }
}

namespace {

// The last place's light pollution zone, so the header has it at once.
QString skyBrightnessPath() { return cacheDir("lightpollution/place.json"); }

} // namespace

void Backend::setSkyBrightness(const QVariantMap &value) {
    if (value == m_skyBrightness) return;
    m_skyBrightness = value;
    emit skyBrightnessChanged();
}

// The zone under the place, read from the atlas on a worker thread: finding
// the row takes a second or so. The answer is kept for the next start.
void Backend::lookupSkyBrightness() {
    if (m_location.isEmpty()) return setSkyBrightness({});
    const double lat = m_location.value("lat").toDouble(), lon = m_location.value("lon").toDouble();

    QFile saved(skyBrightnessPath());
    if (saved.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(saved.readAll()).object();
        if (o.value("lat").toDouble() == lat && o.value("lon").toDouble() == lon && o.contains("zone")) {
            const int zone = o.value("zone").toInt(-1);
            return setSkyBrightness(zone < 0 ? QVariantMap{{"missing", true}} : LightPollution::report(zone));
        }
    }

    setSkyBrightness({{"pending", true}});
    if (!QFileInfo::exists(LightPollution::atlasFile())) return fetchAtlas();

    QPointer<Backend> self(this);
    QThreadPool::globalInstance()->start([self, lat, lon] {
        QFile atlas(LightPollution::atlasFile());
        QRgb color = 0;
        QString error;
        const bool read = atlas.open(QIODevice::ReadOnly) && LightPollution::pixelColor(atlas, lat, lon, &color, &error);
        const int zone = read ? LightPollution::zoneOf(color) : -1;
        const bool outside = !read && error == QLatin1String("outside the atlas");
        if (!self) return;
        QMetaObject::invokeMethod(self.data(), [self, lat, lon, zone, outside] {
            if (!self) return;
            Backend *b = self.data();
            if (b->m_location.value("lat").toDouble() != lat || b->m_location.value("lon").toDouble() != lon) return;
            if (zone < 0 && !outside) {
                // An unreadable atlas is downloaded again next time.
                QFile::remove(LightPollution::atlasFile());
                return b->setSkyBrightness({});
            }
            b->setSkyBrightness(zone < 0 ? QVariantMap{{"missing", true}} : LightPollution::report(zone));
            QDir().mkpath(QFileInfo(skyBrightnessPath()).absolutePath());
            QSaveFile out(skyBrightnessPath());
            if (out.open(QIODevice::WriteOnly)) {
                out.write(QJsonDocument(QJsonObject{{"lat", lat}, {"lon", lon}, {"zone", zone}}).toJson());
                out.commit();
            }
        }, Qt::QueuedConnection);
    });
}

// The atlas is 13 MB and changes once a year: downloaded the first time a
// place or the map's light pollution layer needs it, then kept.
void Backend::fetchAtlas() {
    if (m_atlasPending) return;
    m_atlasPending = true;
    begin();
    QNetworkRequest r = request(QUrl(LightPollution::atlasUrl()));
    r.setTransferTimeout(120000);
    QNetworkReply *reply = m_network.get(r);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        end();
        m_atlasPending = false;
        const auto failed = [this] {
            if (m_skyBrightness.value("pending").toBool()) setSkyBrightness({});
            if (m_lightMapState == QLatin1String("preparing")) setLightMapState("failed");
        };
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError || !data.startsWith("\x89PNG")) return failed();
        QDir().mkpath(QFileInfo(LightPollution::atlasFile()).absolutePath());
        QSaveFile out(LightPollution::atlasFile());
        if (!out.open(QIODevice::WriteOnly)) return failed();
        out.write(data);
        if (!out.commit()) return failed();
        if (m_skyBrightness.value("pending").toBool()) lookupSkyBrightness();
        if (m_lightMapState == QLatin1String("preparing")) {
            m_lightMapState = "off"; // so prepareLightMap goes on to recode it
            prepareLightMap();
        }
    });
}

// The location map's light pollution layer.
QString Backend::lightMapSettingPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/astrographer/light-pollution-map";
}

void Backend::setLightMapShown(bool shown) {
    if (shown == m_lightMapShown) return;
    m_lightMapShown = shown;
    emit lightMapChanged();
    if (shown) {
        QDir().mkpath(QFileInfo(lightMapSettingPath()).absolutePath());
        QFile on(lightMapSettingPath());
        if (on.open(QIODevice::WriteOnly)) on.write("on\n");
        if (m_lightMapState == QLatin1String("failed")) m_lightMapState = "off"; // try again
        prepareLightMap();
    } else {
        QFile::remove(lightMapSettingPath());
    }
}

void Backend::setLightMapState(const QString &state) {
    if (state == m_lightMapState) return;
    m_lightMapState = state;
    emit lightMapChanged();
}

std::shared_ptr<const LightPollution::ZoneMap> Backend::zoneMap() const {
    QMutexLocker lock(&m_zoneMapLock);
    return m_zoneMap;
}

QVariantList Backend::lightZones() const {
    QVariantList list;
    for (const auto &z : LightPollution::zones())
        list << QVariantMap{{"zone", QString::fromLatin1(z.name)}, {"bortle", z.bortle}, {"color", QColor(z.color).name()}};
    return list;
}

// Opens the recoded atlas; the first time, downloads the atlas if need be
// and recodes it on a worker thread, which takes a few seconds.
void Backend::prepareLightMap() {
    if (m_lightMapState != QLatin1String("off")) return;
    if (auto map = LightPollution::ZoneMap::open(LightPollution::zoneMapFile())) {
        QMutexLocker lock(&m_zoneMapLock);
        m_zoneMap = map;
        lock.unlock();
        return setLightMapState("ready");
    }
    setLightMapState("preparing");
    if (!QFileInfo::exists(LightPollution::atlasFile())) return fetchAtlas();

    begin();
    QPointer<Backend> self(this);
    QThreadPool::globalInstance()->start([self] {
        QFile atlas(LightPollution::atlasFile());
        QString error;
        const bool built = atlas.open(QIODevice::ReadOnly)
                           && LightPollution::ZoneMap::build(atlas, LightPollution::zoneMapFile(), &error);
        if (!built) qWarning("light pollution map: %s", qPrintable(error));
        auto map = built ? LightPollution::ZoneMap::open(LightPollution::zoneMapFile(), &error) : nullptr;
        if (!self) return;
        QMetaObject::invokeMethod(self.data(), [self, map] {
            if (!self) return;
            Backend *b = self.data();
            b->end();
            if (!map) return b->setLightMapState("failed");
            QMutexLocker lock(&b->m_zoneMapLock);
            b->m_zoneMap = map;
            lock.unlock();
            b->setLightMapState("ready");
        }, Qt::QueuedConnection);
    });
}

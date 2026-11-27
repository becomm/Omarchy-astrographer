#include "backend.h"

#include <algorithm>
#include <cmath>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGeoPositionInfoSource>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrlQuery>

namespace {

QString cachePath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + "/astrographer/location.json";
}

QNetworkRequest request(const QUrl &url) {
    QNetworkRequest r(url);
    r.setHeader(QNetworkRequest::UserAgentHeader, "astrographer/0.1");
    r.setTransferTimeout(15000);
    return r;
}

// Services that place a computer from its public address, tried in turn.
const QStringList AddressServices = {"https://ipapi.co/json/", "https://ipwho.is/"};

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
    m_positionTimeout.setSingleShot(true);
    m_positionTimeout.setInterval(10000);
    connect(&m_positionTimeout, &QTimer::timeout, this, [this] {
        if (m_position) m_position->stopUpdates();
        end();
        locateByAddress();
    });

    // Start from the last place we knew, so the sky shows at once while the
    // location is looked up again.
    QFile cache(cachePath());
    if (cache.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(cache.readAll()).object();
        if (o.contains("lat") && o.contains("lon")) {
            m_location = o.toVariantMap();
            m_location["cached"] = true;
        }
    }
    m_tick.start();
    m_weatherTimer.start();
    if (!m_location.isEmpty()) recompute();
    locate();
}

void Backend::refresh() { locate(); }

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

void Backend::locate() {
    // A location written by hand wins: it is how to plan for a dark site
    // rather than the sofa.
    QFile config(configPath());
    if (config.open(QIODevice::ReadOnly)) {
        const QStringList parts = QString::fromUtf8(config.readAll()).simplified().split(' ');
        bool okLat = false, okLon = false;
        const double lat = parts.value(0).toDouble(&okLat), lon = parts.value(1).toDouble(&okLon);
        if (okLat && okLon && std::abs(lat) <= 90 && std::abs(lon) <= 180) {
            setLocation(lat, lon, parts.mid(2).join(' '), "config");
            return;
        }
        m_locationError = tr("%1 should hold \"latitude longitude [name]\"").arg(configPath());
        emit locationChanged();
    }
    locateByPosition();
}

void Backend::locateByPosition() {
    if (!m_position) {
        m_position = QGeoPositionInfoSource::createDefaultSource({{"desktopId", "astrographer"}}, this);
        if (m_position) {
            connect(m_position, &QGeoPositionInfoSource::positionUpdated, this, [this](const QGeoPositionInfo &info) {
                if (!m_positionTimeout.isActive()) return;
                m_positionTimeout.stop();
                end();
                const auto c = info.coordinate();
                setLocation(c.latitude(), c.longitude(), {}, "position");
            });
            connect(m_position, &QGeoPositionInfoSource::errorOccurred, this, [this] {
                if (!m_positionTimeout.isActive()) return;
                m_positionTimeout.stop();
                end();
                locateByAddress();
            });
        }
    }
    if (!m_position) {
        locateByAddress();
        return;
    }
    begin();
    m_positionTimeout.start();
    m_position->requestUpdate(int(m_positionTimeout.interval()));
}

void Backend::locateByAddress(int index) {
    if (index >= AddressServices.size()) {
        m_locationError = m_location.isEmpty()
            ? tr("Couldn't find this computer's location. Write \"latitude longitude\" to %1.").arg(configPath())
            : tr("Couldn't refresh the location; using the last known place.");
        emit locationChanged();
        return;
    }
    begin();
    QNetworkReply *reply = m_network.get(request(QUrl(AddressServices[index])));
    connect(reply, &QNetworkReply::finished, this, [this, reply, index] {
        reply->deleteLater();
        end();
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        if (reply->error() != QNetworkReply::NoError || !o.value("latitude").isDouble() || !o.value("longitude").isDouble()) {
            locateByAddress(index + 1);
            return;
        }
        const QString country = o.value("country_name").toString(o.value("country").toString());
        const QString city = o.value("city").toString();
        setLocation(o.value("latitude").toDouble(), o.value("longitude").toDouble(),
                    city.isEmpty() ? country : country.isEmpty() ? city : city + ", " + country, "network");
    });
}

void Backend::setLocation(double lat, double lon, const QString &name, const QString &source) {
    m_location = {{"lat", lat}, {"lon", lon}, {"name", name}, {"source", source}};
    m_locationError.clear();
    emit locationChanged();

    QDir().mkpath(QFileInfo(cachePath()).absolutePath());
    QSaveFile cache(cachePath());
    if (cache.open(QIODevice::WriteOnly)) {
        cache.write(QJsonDocument(QJsonObject::fromVariantMap(m_location)).toJson());
        cache.commit();
    }
    recompute();
    fetchWeather();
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
    q.addQueryItem("timezone", "UTC");
    q.addQueryItem("past_days", "1");
    q.addQueryItem("forecast_days", "3");
    url.setQuery(q);

    begin();
    QNetworkReply *reply = m_network.get(request(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        end();
        QString error;
        const auto hours = Planner::parseForecast(reply->readAll(), &error);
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
    m_targets = Planner::rankTargets(o, n, 10);
    // In daylight the sky overhead is no use for planning, so the map opens on
    // tonight's first dark sky; at night it follows the clock.
    const bool dark = !n.valid() || (now >= n.dusk && now <= n.dawn);
    const double skyTime = (dark ? now : n.dusk) + m_skyOffset / 1440.0;
    m_sky = Planner::skyMap(skyTime, o, m_targets);
    m_sky["time"] = (skyTime - 2440587.5) * 86400000.0;
    m_sky["live"] = dark && m_skyOffset == 0;
    m_weather = Planner::weatherReport(m_hours, n);
    m_updatedAt = QDateTime::currentMSecsSinceEpoch();
    emit updated();
    emit weatherChanged();
}

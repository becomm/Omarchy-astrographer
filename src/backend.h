#pragma once

#include <QDateTime>
#include <QHash>
#include <QMutex>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QVariantMap>

#include <memory>

#include "lightpollution.h"
#include "planner.h"
#include "skydata.h"

// Plans for the place picked on the map: fetches tonight's forecast, and keeps every
// panel's numbers current. QML only reads the maps it publishes.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap location READ location NOTIFY locationChanged)
    Q_PROPERTY(QVariantMap night READ night NOTIFY updated)
    Q_PROPERTY(QVariantMap moon READ moon NOTIFY updated)
    Q_PROPERTY(QVariantMap sky READ sky NOTIFY updated)
    Q_PROPERTY(QVariantList targets READ targets NOTIFY updated)
    Q_PROPERTY(QVariantMap weather READ weather NOTIFY weatherChanged)
    Q_PROPERTY(QString locationError READ locationError NOTIFY locationChanged)
    Q_PROPERTY(QString weatherError READ weatherError NOTIFY weatherChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double updatedAt READ updatedAt NOTIFY updated)
    // Wikipedia's picture and opening lines for each target, keyed by id.
    Q_PROPERTY(QVariantMap objectInfo READ objectInfo NOTIFY objectInfoChanged)
    // The place's IANA time zone ("America/Santiago"), or empty until known.
    Q_PROPERTY(QString timeZone READ timeZone NOTIFY timeZoneChanged)
    // How light-polluted the place's sky is, from the light pollution atlas:
    // {zone, bortle, darkest, brightest, color}; {pending: true} while the
    // atlas downloads or is read, {missing: true} outside it, empty when
    // unknown.
    Q_PROPERTY(QVariantMap skyBrightness READ skyBrightness NOTIFY skyBrightnessChanged)
    // The light pollution layer on the location map: whether it is switched
    // on (kept for the next start), and how its tiles are coming along:
    // "off", "preparing" (downloading or recoding the atlas), "ready" or
    // "failed".
    Q_PROPERTY(bool lightMapShown READ lightMapShown WRITE setLightMapShown NOTIFY lightMapChanged)
    Q_PROPERTY(QString lightMap READ lightMap NOTIFY lightMapChanged)
    // The atlas zones for the layer's key: [{zone, bortle, color}].
    Q_PROPERTY(QVariantList lightZones READ lightZones CONSTANT)

public:
    explicit Backend(QObject *parent = nullptr);

    QVariantMap location() const { return m_location; }
    QVariantMap night() const { return m_night; }
    QVariantMap moon() const { return m_moon; }
    QVariantMap sky() const { return m_sky; }
    QVariantList targets() const { return m_targets; }
    QVariantMap weather() const { return m_weather; }
    QString locationError() const { return m_locationError; }
    QString weatherError() const { return m_weatherError; }
    bool busy() const { return m_pending > 0; }
    double updatedAt() const { return m_updatedAt; }
    QVariantMap objectInfo() const { return m_objectInfo; }
    QString timeZone() const { return m_timeZone; }
    QVariantMap skyBrightness() const { return m_skyBrightness; }
    bool lightMapShown() const { return m_lightMapShown; }
    void setLightMapShown(bool shown);
    QString lightMap() const { return m_lightMapState; }
    QVariantList lightZones() const;
    // The layer's tiles come from here, on the image provider's threads.
    std::shared_ptr<const LightPollution::ZoneMap> zoneMap() const;

    // Seconds east of UTC at the place, at that moment (milliseconds since
    // the epoch); this computer's own offset while the place's is unknown.
    Q_INVOKABLE int utcOffset(double msecs) const;
    // Whether the place keeps the same clock as this computer right now.
    Q_INVOKABLE bool sameTimeAsHere() const;

    // Space: refetch the forecast.
    Q_INVOKABLE void refresh();

    // The place picked on the map. Saved, and every panel is worked out
    // again for it.
    Q_INVOKABLE void setLocation(double lat, double lon, const QString &name);
    // Asks OpenStreetMap the name of the town at a point; answers with
    // placeFound.
    Q_INVOKABLE void lookupPlace(double lat, double lon);
    // Places matching a search; answers with placesFound.
    Q_INVOKABLE void searchPlaces(const QString &query);

    // Left and Right: move the sky map through the night, half an hour a step.
    Q_INVOKABLE void shiftSky(int minutes);
    Q_INVOKABLE void resetSky();

    static QString configPath();

signals:
    void locationChanged();
    void updated();
    void weatherChanged();
    void busyChanged();
    void objectInfoChanged();
    void timeZoneChanged();
    void skyBrightnessChanged();
    void lightMapChanged();
    void placeFound(double lat, double lon, const QString &name);
    void placesFound(const QString &query, const QVariantList &places, const QString &error);

private:
    void loadLocation();
    void setTimeZone(const QString &id);
    static QString timeZonePath();
    void saveLocation();
    void fetchObjectInfo();
    void fetchImages();
    void loadCatalog();
    void fetchCatalog();
    void fetchWeather();
    void lookupSkyBrightness();
    void fetchAtlas();
    void setSkyBrightness(const QVariantMap &value);
    void prepareLightMap();
    void setLightMapState(const QString &state);
    static QString lightMapSettingPath();
    void recompute();
    void begin();
    void end();

    QNetworkAccessManager m_network;
    QTimer m_tick, m_weatherTimer;

    QVariantMap m_location, m_night, m_moon, m_sky, m_weather, m_objectInfo, m_skyBrightness;
    bool m_atlasPending = false;
    bool m_lightMapShown = false;
    QString m_lightMapState = QStringLiteral("off");
    mutable QMutex m_zoneMapLock;
    std::shared_ptr<const LightPollution::ZoneMap> m_zoneMap;
    QSet<QString> m_infoPending, m_imagePending;
    QHash<QString, qint64> m_imageRetryAt; // seconds since the epoch
    SkyData::Sky m_catalog;
    QVariantList m_targets;
    QVector<Planner::Hour> m_hours;
    QString m_locationError, m_weatherError, m_timeZone;
    int m_pending = 0;
    int m_skyOffset = 0; // minutes
    double m_updatedAt = 0;
};

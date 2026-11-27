#pragma once

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

#include "planner.h"

class QGeoPositionInfoSource;

// Finds where the laptop is, fetches tonight's forecast, and keeps every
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

    // Space: find the location again and refetch the forecast.
    Q_INVOKABLE void refresh();

    // Left and Right: move the sky map through the night, half an hour a step.
    Q_INVOKABLE void shiftSky(int minutes);
    Q_INVOKABLE void resetSky();

    static QString configPath();

signals:
    void locationChanged();
    void updated();
    void weatherChanged();
    void busyChanged();

private:
    void locate();
    void locateByPosition();
    void locateByAddress(int index = 0);
    void setLocation(double lat, double lon, const QString &name, const QString &source);
    void fetchWeather();
    void recompute();
    void begin();
    void end();

    QNetworkAccessManager m_network;
    QGeoPositionInfoSource *m_position = nullptr;
    QTimer m_positionTimeout, m_tick, m_weatherTimer;

    QVariantMap m_location, m_night, m_moon, m_sky, m_weather;
    QVariantList m_targets;
    QVector<Planner::Hour> m_hours;
    QString m_locationError, m_weatherError;
    int m_pending = 0;
    int m_skyOffset = 0; // minutes
    double m_updatedAt = 0;
};

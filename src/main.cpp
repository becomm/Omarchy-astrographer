// Astrographer — tonight's sky at a glance: clouds, the Moon, the stars
// overhead, and the deep-sky objects most worth a camera.

#include <QGuiApplication>
#include <QIcon>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QQmlNetworkAccessManagerFactory>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <QTimer>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QUrl>

#include "backend.h"
#include "theme.h"
#include "translator.h"

namespace {

// The location map's tiles load through QML's network access. Tile servers
// ask clients to name themselves, and to keep what they've fetched.
class TileNetwork : public QNetworkAccessManager {
public:
    explicit TileNetwork(QObject *parent) : QNetworkAccessManager(parent) {
        auto *cache = new QNetworkDiskCache(this);
        cache->setCacheDirectory(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                                 + "/astrographer/tiles");
        cache->setMaximumCacheSize(200 * 1024 * 1024);
        setCache(cache);
    }

protected:
    QNetworkReply *createRequest(Operation op, const QNetworkRequest &original, QIODevice *data) override {
        QNetworkRequest r(original);
        r.setHeader(QNetworkRequest::UserAgentHeader, "astrographer/0.2 (+https://github.com/becomm/Omarchy-astrographer)");
        r.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
        return QNetworkAccessManager::createRequest(op, r, data);
    }
};

class TileNetworkFactory : public QQmlNetworkAccessManagerFactory {
public:
    QNetworkAccessManager *create(QObject *parent) override { return new TileNetwork(parent); }
};

// The location map's light pollution layer: image://lightpollution/z/x/y,
// drawn from the recoded atlas on Qt's loader threads.
class LightPollutionTiles : public QQuickImageProvider {
public:
    explicit LightPollutionTiles(const Backend *backend)
        : QQuickImageProvider(QQuickImageProvider::Image, QQuickImageProvider::ForceAsynchronousImageLoading),
          m_backend(backend) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &) override {
        const QStringList parts = id.split('/');
        const auto map = m_backend->zoneMap();
        QImage tile = map && parts.size() == 3 ? map->tile(parts[0].toInt(), parts[1].toInt(), parts[2].toInt())
                                               : QImage(256, 256, QImage::Format_ARGB32_Premultiplied);
        if (!map || parts.size() != 3) tile.fill(Qt::transparent);
        if (size) *size = tile.size();
        return tile;
    }

private:
    const Backend *m_backend;
};

} // namespace

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("astrographer");
    app.setApplicationVersion("0.2.1");

    // Matches the window to astrographer.desktop, so the compositor (Wayland
    // app_id) and the launcher pick up the installed icon.
    app.setDesktopFileName("astrographer");
    app.setWindowIcon(QIcon::fromTheme("astrographer"));

    QQuickStyle::setStyle("Material");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;

    TileNetworkFactory tiles; // outlives the engine that uses it
    QQmlApplicationEngine engine;
    engine.setNetworkAccessManagerFactory(&tiles);
    engine.addImageProvider("lightpollution", new LightPollutionTiles(&backend)); // the engine owns it
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    // For the README's pictures (bin/screenshots): wait for the forecast and
    // the pictures, set the view up, save the window as a PNG and quit.
    const QString shot = qEnvironmentVariable("ASTROGRAPHER_SHOT");
    if (!shot.isEmpty()) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        const QStringList size = qEnvironmentVariable("ASTROGRAPHER_SHOT_SIZE", "1480x920").split('x');
        window->resize(size.value(0).toInt(), size.value(1).toInt());
        const int wait = qEnvironmentVariableIntegerValue("ASTROGRAPHER_SHOT_WAIT").value_or(12000);
        QTimer::singleShot(wait, window, [window, shot] {
            QMetaObject::invokeMethod(window, "shoot", Q_ARG(QVariant, qEnvironmentVariable("ASTROGRAPHER_SHOT_ACTIONS", "{}")));
            const int settle = qEnvironmentVariableIntegerValue("ASTROGRAPHER_SHOT_SETTLE").value_or(4000);
            QTimer::singleShot(settle, window, [window, shot] {
                window->grabWindow().save(shot);
                QCoreApplication::quit();
            });
        });
    }

    return app.exec();
}

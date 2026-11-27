// Astrographer — tonight's sky at a glance: clouds, the Moon, the stars
// overhead, and the deep-sky objects most worth a camera.

#include <QGuiApplication>
#include <QIcon>
#include <QNetworkAccessManager>
#include <QNetworkDiskCache>
#include <QQmlNetworkAccessManagerFactory>
#include <QQmlApplicationEngine>
#include <QQmlContext>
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
        r.setHeader(QNetworkRequest::UserAgentHeader, "astrographer/0.1 (+https://github.com/becomm/Omarchy-astrographer)");
        r.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::PreferCache);
        return QNetworkAccessManager::createRequest(op, r, data);
    }
};

class TileNetworkFactory : public QQmlNetworkAccessManagerFactory {
public:
    QNetworkAccessManager *create(QObject *parent) override { return new TileNetwork(parent); }
};

} // namespace

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("astrographer");
    app.setApplicationVersion("0.1.0");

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
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}

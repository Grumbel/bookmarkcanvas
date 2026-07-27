#include "BookmarkStore.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

QString BookmarkStore::dataDir()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::homePath() + "/.local/share/bookmarkcanvas";
    QDir().mkpath(dir);
    return dir;
}

QString BookmarkStore::thumbnailsDir()
{
    QString dir = dataDir() + "/thumbnails";
    QDir().mkpath(dir);
    return dir;
}

QString BookmarkStore::canvasFilePath()
{
    return dataDir() + "/canvas.json";
}

QVector<BookmarkRecord> BookmarkStore::load()
{
    QVector<BookmarkRecord> result;
    QFile f(canvasFilePath());
    if (!f.open(QIODevice::ReadOnly))
        return result;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isArray())
        return result;

    for (const QJsonValue &v : doc.array()) {
        QJsonObject o = v.toObject();
        BookmarkRecord r;
        r.id = o.value("id").toString();
        r.url = o.value("url").toString();
        r.title = o.value("title").toString();
        r.browserCmd = o.value("browserCmd").toString();
        r.thumbnailPath = o.value("thumbnailPath").toString();
        r.cropMode = o.value("cropMode").toString("crop4x3") == "full" ? CropMode::FullPage : CropMode::Crop4x3;
        r.pos = QPointF(o.value("x").toDouble(), o.value("y").toDouble());
        r.size = QSizeF(o.value("w").toDouble(240), o.value("h").toDouble(200));
        if (!r.id.isEmpty() && !r.url.isEmpty())
            result.append(r);
    }
    return result;
}

void BookmarkStore::save(const QVector<BookmarkRecord> &records)
{
    QJsonArray arr;
    for (const BookmarkRecord &r : records) {
        QJsonObject o;
        o["id"] = r.id;
        o["url"] = r.url;
        o["title"] = r.title;
        o["browserCmd"] = r.browserCmd;
        o["thumbnailPath"] = r.thumbnailPath;
        o["cropMode"] = r.cropMode == CropMode::FullPage ? "full" : "crop4x3";
        o["x"] = r.pos.x();
        o["y"] = r.pos.y();
        o["w"] = r.size.width();
        o["h"] = r.size.height();
        arr.append(o);
    }
    QFile f(canvasFilePath());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        f.close();
    }
}

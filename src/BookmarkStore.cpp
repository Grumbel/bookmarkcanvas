#include "BookmarkStore.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

QString BookmarkStore::dataDir()
{
    // Optional override for tests / portable runs.
    const QByteArray env = qgetenv("BOOKMARKCANVAS_DATA_DIR");
    if (!env.isEmpty()) {
        const QString dir = QString::fromLocal8Bit(env);
        QDir().mkpath(dir);
        return dir;
    }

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

static BookmarkRecord bookmarkFromJson(const QJsonObject &o)
{
    BookmarkRecord r;
    r.id = o.value("id").toString();
    r.url = o.value("url").toString();
    r.title = o.value("title").toString();
    r.browserCmd = o.value("browserCmd").toString();
    r.thumbnailPath = o.value("thumbnailPath").toString();
    r.cropMode = o.value("cropMode").toString("crop4x3") == "full" ? CropMode::FullPage : CropMode::Crop4x3;
    r.pos = QPointF(o.value("x").toDouble(), o.value("y").toDouble());
    r.size = QSizeF(o.value("w").toDouble(240), o.value("h").toDouble(200));
    return r;
}

static QJsonObject bookmarkToJson(const BookmarkRecord &r)
{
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
    return o;
}

static NoteRecord noteFromJson(const QJsonObject &o)
{
    NoteRecord r;
    r.id = o.value("id").toString();
    r.text = o.value("text").toString();
    r.color = QColor(o.value("color").toString("#FFE08A"));
    r.fontPointSize = o.value("fontSize").toDouble(12.0);
    r.pos = QPointF(o.value("x").toDouble(), o.value("y").toDouble());
    r.size = QSizeF(o.value("w").toDouble(200), o.value("h").toDouble(160));
    return r;
}

static QJsonObject noteToJson(const NoteRecord &r)
{
    QJsonObject o;
    o["id"] = r.id;
    o["text"] = r.text;
    o["color"] = r.color.name();
    o["fontSize"] = r.fontPointSize;
    o["x"] = r.pos.x();
    o["y"] = r.pos.y();
    o["w"] = r.size.width();
    o["h"] = r.size.height();
    return o;
}

CanvasData BookmarkStore::loadFromFile(const QString &path)
{
    CanvasData data;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return data;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();

    if (doc.isArray()) {
        // Old format: a bare array of bookmarks, no notes yet.
        for (const QJsonValue &v : doc.array()) {
            BookmarkRecord r = bookmarkFromJson(v.toObject());
            if (!r.id.isEmpty() && !r.url.isEmpty())
                data.bookmarks.append(r);
        }
        return data;
    }

    if (!doc.isObject())
        return data;

    QJsonObject root = doc.object();
    for (const QJsonValue &v : root.value("bookmarks").toArray()) {
        BookmarkRecord r = bookmarkFromJson(v.toObject());
        if (!r.id.isEmpty() && !r.url.isEmpty())
            data.bookmarks.append(r);
    }
    for (const QJsonValue &v : root.value("notes").toArray()) {
        NoteRecord r = noteFromJson(v.toObject());
        if (!r.id.isEmpty())
            data.notes.append(r);
    }
    return data;
}

bool BookmarkStore::saveToFile(const QString &path, const CanvasData &data)
{
    QJsonArray bookmarksArr;
    for (const BookmarkRecord &r : data.bookmarks)
        bookmarksArr.append(bookmarkToJson(r));

    QJsonArray notesArr;
    for (const NoteRecord &r : data.notes)
        notesArr.append(noteToJson(r));

    QJsonObject root;
    root["bookmarks"] = bookmarksArr;
    root["notes"] = notesArr;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}

CanvasData BookmarkStore::load()
{
    return loadFromFile(canvasFilePath());
}

void BookmarkStore::save(const CanvasData &data)
{
    saveToFile(canvasFilePath(), data);
}

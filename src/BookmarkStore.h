#pragma once

#include <QString>
#include <QVector>
#include <QPointF>
#include <QSizeF>
#include <QColor>
#include "BookmarkItem.h"

struct BookmarkRecord {
    QString id;
    QString url;
    QString title;
    QString browserCmd;
    QString thumbnailPath;
    CropMode cropMode = CropMode::Crop4x3;
    QPointF pos;
    QSizeF size;
};

struct NoteRecord {
    QString id;
    QString text;
    QColor color;
    qreal fontPointSize = 12.0;
    QPointF pos;
    QSizeF size;
};

struct CanvasData {
    QVector<BookmarkRecord> bookmarks;
    QVector<NoteRecord> notes;
};

// Loads/saves the canvas (bookmark + note positions, sizes, and metadata)
// as JSON under the user's local data directory.
class BookmarkStore
{
public:
    static QString dataDir();
    static QString thumbnailsDir();
    static QString canvasFilePath();

    // Path-based API (used by the app and by the round-trip smoke test).
    static CanvasData loadFromFile(const QString &path);
    static bool saveToFile(const QString &path, const CanvasData &data);

    static CanvasData load();
    static void save(const CanvasData &data);
};

#pragma once

#include <QString>
#include <QVector>
#include <QPointF>
#include <QSizeF>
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

// Loads/saves the canvas (bookmark positions, sizes, and metadata) as JSON
// under the user's local data directory.
class BookmarkStore
{
public:
    static QString dataDir();
    static QString thumbnailsDir();
    static QString canvasFilePath();

    static QVector<BookmarkRecord> load();
    static void save(const QVector<BookmarkRecord> &records);
};

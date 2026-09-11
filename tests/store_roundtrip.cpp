// Smoke test: BookmarkStore JSON save/load round-trip (no GUI).
#include "BookmarkStore.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cmath>
#include <cstdio>

static bool near(qreal a, qreal b)
{
    return std::fabs(a - b) < 1e-6;
}

static int fail(const char *msg)
{
    std::fprintf(stderr, "store_roundtrip FAIL: %s\n", msg);
    return 1;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("bookmarkcanvas"));
    QCoreApplication::setOrganizationName(QStringLiteral("bookmarkcanvas"));

    QTemporaryDir tmp;
    if (!tmp.isValid())
        return fail("could not create temporary directory");

    const QString path = tmp.filePath(QStringLiteral("canvas.json"));

    CanvasData in;
    BookmarkRecord b;
    b.id = QStringLiteral("bm-1");
    b.url = QStringLiteral("https://example.com/path");
    b.title = QStringLiteral("Example Title");
    b.browserCmd = QStringLiteral("firefox");
    b.thumbnailPath = QStringLiteral("/tmp/thumb.png");
    b.cropMode = CropMode::FullPage;
    b.pos = QPointF(12.5, -30.25);
    b.size = QSizeF(320, 240);
    in.bookmarks.append(b);

    NoteRecord n;
    n.id = QStringLiteral("note-1");
    n.text = QStringLiteral("Hello\nworld");
    n.color = QColor(QStringLiteral("#FFE08A"));
    n.fontPointSize = 18.5;
    n.pos = QPointF(100, 200);
    n.size = QSizeF(180, 120);
    in.notes.append(n);

    if (!BookmarkStore::saveToFile(path, in))
        return fail("saveToFile returned false");
    if (!QFile::exists(path))
        return fail("canvas.json was not created");

    const CanvasData out = BookmarkStore::loadFromFile(path);
    if (out.bookmarks.size() != 1)
        return fail("expected 1 bookmark");
    if (out.notes.size() != 1)
        return fail("expected 1 note");

    const BookmarkRecord &ob = out.bookmarks.front();
    if (ob.id != b.id || ob.url != b.url || ob.title != b.title
        || ob.browserCmd != b.browserCmd || ob.thumbnailPath != b.thumbnailPath
        || ob.cropMode != CropMode::FullPage)
        return fail("bookmark fields mismatch");
    if (!near(ob.pos.x(), b.pos.x()) || !near(ob.pos.y(), b.pos.y())
        || !near(ob.size.width(), b.size.width()) || !near(ob.size.height(), b.size.height()))
        return fail("bookmark geometry mismatch");

    const NoteRecord &on = out.notes.front();
    if (on.id != n.id || on.text != n.text || on.color.name() != n.color.name())
        return fail("note fields mismatch");
    if (!near(on.fontPointSize, n.fontPointSize)
        || !near(on.pos.x(), n.pos.x()) || !near(on.pos.y(), n.pos.y())
        || !near(on.size.width(), n.size.width()) || !near(on.size.height(), n.size.height()))
        return fail("note geometry mismatch");

    // Legacy format: bare JSON array of bookmarks must still load.
    const QString legacyPath = tmp.filePath(QStringLiteral("legacy.json"));
    {
        QFile f(legacyPath);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return fail("could not write legacy.json");
        f.write(R"([{"id":"old","url":"https://old.example","title":"Old","x":1,"y":2,"w":10,"h":20}])");
        f.close();
    }
    const CanvasData legacy = BookmarkStore::loadFromFile(legacyPath);
    if (legacy.bookmarks.size() != 1 || legacy.bookmarks.front().id != QLatin1String("old"))
        return fail("legacy array format not loaded");
    if (!legacy.notes.isEmpty())
        return fail("legacy format should have no notes");

    std::fprintf(stdout, "store_roundtrip OK\n");
    return 0;
}

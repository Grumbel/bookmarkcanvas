#pragma once

#include <QObject>
#include <QQueue>
#include <QProcess>
#include <QStringList>

// Renders a website thumbnail by shelling out to a Chromium-family browser's
// headless screenshot mode, e.g.:
//   brave-browser --headless --disable-gpu --window-size=1280,720 \
//       --screenshot=thumbnail.png https://example.com
// Jobs are processed one at a time (headless browser launches are heavy).
class ThumbnailGenerator : public QObject
{
    Q_OBJECT
public:
    explicit ThumbnailGenerator(QObject *parent = nullptr);

    // preferredBrowser: best-guess command for the browser the bookmark was
    // dragged from (may be empty). It is tried first, then a list of common
    // Chromium-family browsers found in PATH.
    void enqueue(const QString &id, const QString &url,
                 const QString &preferredBrowser, const QString &outputPath);

signals:
    void thumbnailReady(QString id, QString outputPath, bool success, QString usedBrowser);

private slots:
    void onProcessFinished(int exitCode, QProcess::ExitStatus status);
    void onProcessError(QProcess::ProcessError error);

private:
    struct Job {
        QString id;
        QString url;
        QString outputPath;
        QStringList candidates;
        int candidateIndex = 0;
    };

    void startNext();
    void tryCurrentCandidate();
    static QStringList chromiumCandidates();
    static QString findExecutable(const QString &name);

    QQueue<Job> m_queue;
    Job m_current;
    bool m_hasCurrent = false;
    QProcess *m_process = nullptr;
};

#include "ThumbnailGenerator.h"

#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>

ThumbnailGenerator::ThumbnailGenerator(QObject *parent) : QObject(parent)
{
    m_process = new QProcess(this);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &ThumbnailGenerator::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this, &ThumbnailGenerator::onProcessError);
}

QStringList ThumbnailGenerator::chromiumCandidates()
{
    return {
        "brave-browser", "google-chrome-stable", "google-chrome", "chromium",
        "chromium-browser", "microsoft-edge", "microsoft-edge-stable",
        "vivaldi-stable", "vivaldi", "thorium-browser"
    };
}

QString ThumbnailGenerator::findExecutable(const QString &name)
{
    return QStandardPaths::findExecutable(name);
}

void ThumbnailGenerator::enqueue(const QString &id, const QString &url,
                                  const QString &preferredBrowser, const QString &outputPath)
{
    Job job;
    job.id = id;
    job.url = url;
    job.outputPath = outputPath;

    // Build the ordered candidate list: preferred browser first (if it's a
    // usable Chromium-family binary), then the general fallback list.
    QStringList ordered;
    if (!preferredBrowser.isEmpty())
        ordered << preferredBrowser;
    for (const QString &c : chromiumCandidates()) {
        if (!ordered.contains(c))
            ordered << c;
    }
    // Only keep candidates that actually resolve to an executable.
    for (const QString &c : ordered) {
        if (!findExecutable(c).isEmpty())
            job.candidates << c;
    }

    m_queue.enqueue(job);
    if (!m_hasCurrent)
        startNext();
}

void ThumbnailGenerator::startNext()
{
    if (m_queue.isEmpty()) {
        m_hasCurrent = false;
        return;
    }
    m_current = m_queue.dequeue();
    m_current.candidateIndex = 0;
    m_hasCurrent = true;
    tryCurrentCandidate();
}

void ThumbnailGenerator::tryCurrentCandidate()
{
    if (m_current.candidateIndex >= m_current.candidates.size()) {
        emit thumbnailReady(m_current.id, m_current.outputPath, false, QString());
        startNext();
        return;
    }

    QDir().mkpath(QFileInfo(m_current.outputPath).absolutePath());

    const QString exe = m_current.candidates[m_current.candidateIndex];
    QStringList args = {
        "--headless=new",
        "--disable-gpu",
        "--hide-scrollbars",
        "--window-size=1280,960",
        "--screenshot=" + m_current.outputPath,
        m_current.url
    };
    m_process->setProperty("browserTried", exe);
    m_process->start(exe, args);
}

void ThumbnailGenerator::onProcessFinished(int exitCode, QProcess::ExitStatus status)
{
    const QString triedBrowser = m_process->property("browserTried").toString();
    bool ok = (status == QProcess::NormalExit && exitCode == 0
               && QFileInfo::exists(m_current.outputPath)
               && QFileInfo(m_current.outputPath).size() > 0);

    if (ok) {
        emit thumbnailReady(m_current.id, m_current.outputPath, true, triedBrowser);
        startNext();
    } else {
        m_current.candidateIndex++;
        tryCurrentCandidate();
    }
}

void ThumbnailGenerator::onProcessError(QProcess::ProcessError error)
{
    Q_UNUSED(error);
    // FailedToStart etc. Advance to the next candidate browser, unless
    // onProcessFinished will also fire for this same failure (it won't for
    // FailedToStart), so only react here for that specific case.
    if (m_process->error() == QProcess::FailedToStart) {
        m_current.candidateIndex++;
        tryCurrentCandidate();
    }
}

#pragma once

#include <QAbstractNativeEventFilter>
#include <QString>
#include <xcb/xcb.h>

// Installs itself as a native (X11/xcb) event filter so it can see the raw
// XDND protocol messages that Qt's drag-and-drop implementation consumes
// internally. From the XdndEnter message we learn the XID of the window
// that started the drag; we then read that window's WM_CLASS to figure out
// which browser it is, and remember a best-guess launch command for it.
class BrowserSource : public QAbstractNativeEventFilter
{
public:
    BrowserSource();

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

    // Best-effort launch command for whichever window most recently started
    // an XDND drag (empty string if unknown / not X11).
    QString lastDragSourceBrowser() const { return m_lastBrowserCmd; }

private:
    QString resolveBrowserForWindow(xcb_connection_t *conn, xcb_window_t win);
    QString wmClassToCommand(const QString &instance, const QString &cls);

    xcb_atom_t m_xdndEnterAtom = 0;
    QString m_lastBrowserCmd;
};

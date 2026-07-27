#include "BrowserSource.h"

#include <QGuiApplication>
#include <QtGui/qguiapplication_platform.h>
#include <xcb/xproto.h>
#include <cstring>

BrowserSource::BrowserSource()
{
    auto *x11App = qApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11App)
        return; // not running on X11 (e.g. Wayland) - detection simply stays unavailable
    xcb_connection_t *conn = x11App->connection();
    if (!conn)
        return;

    xcb_intern_atom_cookie_t cookie = xcb_intern_atom(conn, 1, strlen("XdndEnter"), "XdndEnter");
    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(conn, cookie, nullptr);
    if (reply) {
        m_xdndEnterAtom = reply->atom;
        free(reply);
    }
}

QString BrowserSource::wmClassToCommand(const QString &instance, const QString &cls)
{
    // WM_CLASS -> likely executable name. Most browsers' WM_CLASS matches
    // (or trivially maps to) their binary name; a few well-known browsers
    // are special-cased because their class name diverges from the binary.
    static const QHash<QString, QString> knownMap = {
        {"navigator", "firefox"},
        {"firefox", "firefox"},
        {"firefox-esr", "firefox-esr"},
        {"librewolf", "librewolf"},
        {"floorp", "floorp"},
        {"google-chrome", "google-chrome"},
        {"chrome", "google-chrome"},
        {"chromium", "chromium"},
        {"chromium-browser", "chromium-browser"},
        {"brave-browser", "brave-browser"},
        {"brave", "brave-browser"},
        {"microsoft-edge", "microsoft-edge"},
        {"vivaldi-stable", "vivaldi-stable"},
        {"vivaldi", "vivaldi"},
        {"opera", "opera"},
        {"thorium-browser", "thorium-browser"},
        {"falkon", "falkon"},
        {"epiphany", "epiphany"},
        {"org.qutebrowser.qutebrowser", "qutebrowser"},
        {"qutebrowser", "qutebrowser"},
    };

    const QString instLower = instance.toLower();
    const QString clsLower = cls.toLower();

    if (knownMap.contains(instLower))
        return knownMap.value(instLower);
    if (knownMap.contains(clsLower))
        return knownMap.value(clsLower);

    // Fall back to the raw instance name (usually already the executable name)
    if (!instLower.isEmpty() && !instLower.contains(' '))
        return instLower;
    if (!clsLower.isEmpty() && !clsLower.contains(' '))
        return clsLower;
    return QString();
}

QString BrowserSource::resolveBrowserForWindow(xcb_connection_t *conn, xcb_window_t win)
{
    // WM_CLASS may live on the toplevel rather than the XDND source window
    // itself (some toolkits use a helper/proxy window for the drag). Walk
    // up the window tree a few steps looking for a window that has it set.
    xcb_window_t current = win;
    for (int depth = 0; depth < 6 && current != XCB_WINDOW_NONE; ++depth) {
        xcb_get_property_cookie_t propCookie = xcb_get_property(
            conn, 0, current, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 0, 1024);
        xcb_get_property_reply_t *propReply = xcb_get_property_reply(conn, propCookie, nullptr);
        if (propReply) {
            int len = xcb_get_property_value_length(propReply);
            if (len > 0) {
                const char *data = static_cast<const char *>(xcb_get_property_value(propReply));
                // WM_CLASS is two NUL-terminated strings: "instance\0class\0"
                QString instance = QString::fromUtf8(data, static_cast<int>(strlen(data)));
                int instLen = static_cast<int>(strlen(data));
                QString cls;
                if (instLen + 1 < len)
                    cls = QString::fromUtf8(data + instLen + 1, len - instLen - 1);
                free(propReply);
                QString guess = wmClassToCommand(instance, cls);
                if (!guess.isEmpty())
                    return guess;
                break;
            }
            free(propReply);
        }

        // No WM_CLASS here - try the parent window.
        xcb_query_tree_cookie_t treeCookie = xcb_query_tree(conn, current);
        xcb_query_tree_reply_t *treeReply = xcb_query_tree_reply(conn, treeCookie, nullptr);
        if (!treeReply)
            break;
        xcb_window_t parent = treeReply->parent;
        xcb_window_t root = treeReply->root;
        free(treeReply);
        if (parent == root || parent == XCB_WINDOW_NONE)
            break;
        current = parent;
    }
    return QString();
}

bool BrowserSource::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *)
{
    if (m_xdndEnterAtom == 0 || eventType != "xcb_generic_event_t")
        return false;

    auto *ev = static_cast<xcb_generic_event_t *>(message);
    const uint8_t responseType = ev->response_type & ~0x80;
    if (responseType != XCB_CLIENT_MESSAGE)
        return false;

    auto *clientMsg = reinterpret_cast<xcb_client_message_event_t *>(ev);
    if (clientMsg->type != m_xdndEnterAtom)
        return false;

    xcb_window_t sourceWindow = clientMsg->data.data32[0];

    auto *x11App = qApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11App)
        return false;
    xcb_connection_t *conn = x11App->connection();
    if (!conn)
        return false;

    QString browser = resolveBrowserForWindow(conn, sourceWindow);
    if (!browser.isEmpty())
        m_lastBrowserCmd = browser;

    return false; // never consume the event - let Qt's DND handling proceed normally
}

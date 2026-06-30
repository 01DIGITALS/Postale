#include <QGuiApplication>
#include <QPixmap>
#include <QScreen>
#include <QString>
#include <QThread>
#include <QWindow>

#include <iostream>
#include <memory>

int main(int argc, char* argv[])
{
    QGuiApplication application{argc, argv};
    if (argc != 3) {
        std::cerr << "Usage: postale_capture_window <window-id> <output.png>\n";
        return 2;
    }

    bool validId = false;
    const auto windowId = QString::fromLocal8Bit(argv[1]).toULongLong(
        &validId,
        0);
    if (!validId) {
        std::cerr << "Invalid window id\n";
        return 2;
    }

    const auto nativeWindowId = static_cast<WId>(windowId);
    const std::unique_ptr<QWindow> foreignWindow{
        QWindow::fromWinId(nativeWindowId)};
    if (foreignWindow) {
        foreignWindow->raise();
        foreignWindow->requestActivate();
        QGuiApplication::processEvents();
        QThread::msleep(250);
    }

    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        std::cerr << "No screen available\n";
        return 1;
    }

    const QPixmap capture = screen->grabWindow(nativeWindowId);
    if (capture.isNull() || !capture.save(argv[2], "PNG")) {
        std::cerr << "Window capture failed\n";
        return 1;
    }

    return 0;
}

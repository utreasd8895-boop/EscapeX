// ============================================================================
//  EscapeX - Interactive Escape Room & Data Structures Visualizer
//  Entry point: loads the dark theme from the Qt resource system and shows
//  the main window.
// ============================================================================

#include <QApplication>
#include <QFont>
#include <QIcon>

#include "GUI/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("EscapeX"));
    QApplication::setOrganizationName(QStringLiteral("EscapeX Team"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/images/icon.png")));

    QFont font = QApplication::font();
    font.setPointSize(10);
    QApplication::setFont(font);

    // The dark theme, the saved language (English / Arabic) and the
    // right-to-left layout are applied by MainWindow.
    MainWindow window;
    window.show();
    return app.exec();
}

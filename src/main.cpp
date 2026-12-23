#include <QApplication>
#include <QMessageBox>

#include "control/Game.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("FlyBird"));
    QApplication::setApplicationVersion(QStringLiteral("1.3.1"));
    QApplication::setApplicationDisplayName(QStringLiteral("候鸟邮局"));
    QApplication::setOrganizationName(QStringLiteral("MigratoryPost"));

    Game game;
    if (!game.startupError().isEmpty()) {
        QMessageBox::critical(nullptr, QStringLiteral("候鸟邮局"), game.startupError());
        return 1;
    }
    game.show();

    return app.exec();
}

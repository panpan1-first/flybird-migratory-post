#include "Game.h"

#include <QApplication>
#include <QIcon>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("FlyBird"));
    QApplication::setApplicationDisplayName(QStringLiteral("候鸟邮局"));
    QCoreApplication::setOrganizationName(QStringLiteral("MigratoryPost"));

    fb::Game game;
    QString error;
    if (!game.init(&error)) {
        QMessageBox::critical(nullptr, QStringLiteral("候鸟邮局"),
                              error.isEmpty() ? QStringLiteral("游戏启动失败，请检查资源文件。") : error);
        return 1;
    }
    game.setWindowTitle(QStringLiteral("候鸟邮局"));
    game.show();
    return app.exec();
}

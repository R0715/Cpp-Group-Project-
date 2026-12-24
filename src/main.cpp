#include "review.h"
#include <QApplication>
#include <QMessageBox>
#include "frontend/mainwindow.h"
#include "backend/game_engine.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("宝可梦对战模拟器");

    // 加载游戏数据
    if (!GameEngine::instance().loadAllData()) {
        QMessageBox::critical(nullptr, "错误", "游戏数据加载失败！\n请检查 resources/ 目录下的数据文件。");
        return -1;
    }

    if (app.arguments().contains("--self-test")) return runChecks();
    MainWindow window;
    window.show();

    return app.exec();
}

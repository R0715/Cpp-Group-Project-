#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QStackedWidget;
class MenuPage;
class TeamEditPage;
class BattlePage;
class AccountPage;

/**
 * @brief 主窗口 —— 使用 QStackedWidget 管理页面切换
 *
 * 页面：MenuPage（主菜单）、TeamEditPage（队伍编辑）、BattlePage（对战画面）
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() = default;

    enum Page { PageAccount, PageMenu, PageTeamEdit, PageBattle };
    void switchTo(Page page);

private:
    QStackedWidget *m_stack;
    AccountPage  *m_accountPage;
    MenuPage    *m_menuPage;
    TeamEditPage *m_teamPage;
    BattlePage  *m_battlePage;
};

#endif // MAINWINDOW_H

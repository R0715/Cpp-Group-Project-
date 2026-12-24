#ifndef MENUPAGE_H
#define MENUPAGE_H

#include <QWidget>

class QPushButton;
class QLabel;

/**
 * @brief 主菜单页面
 *
 * 提供：开始对战、队伍编辑、读取存档、退出游戏
 */
class MenuPage : public QWidget {
    Q_OBJECT

public:
    explicit MenuPage(QWidget *parent = nullptr);

signals:
    void startBattle();     // 开始对战 → 跳转队伍编辑
    void editTeam();        // 仅编辑队伍
    void loadGame();        // 读取存档
    void quit();            // 退出
    void logout();          // 登出账号

private:
    QPushButton *m_btnStart;
    QPushButton *m_btnEdit;
    QPushButton *m_btnLoad;
    QPushButton *m_btnLogout;
    QPushButton *m_btnQuit;
};

#endif // MENUPAGE_H

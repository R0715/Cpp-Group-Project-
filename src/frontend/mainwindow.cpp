#include "review.h"
#include <QComboBox>
#include "frontend/mainwindow.h"
#include "frontend/accountpage.h"
#include "frontend/menupage.h"
#include "frontend/teameditpage.h"
#include "frontend/battlepage.h"
#include "backend/game_engine.h"

#include <QStackedWidget>
#include <QMessageBox>
#include <QFileDialog>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("宝可梦对战模拟器");
    resize(1024, 720);

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    m_accountPage = new AccountPage();
    m_menuPage   = new MenuPage();
    m_teamPage   = new TeamEditPage();
    m_battlePage = new BattlePage();

    m_stack->addWidget(m_accountPage);
    m_stack->addWidget(m_menuPage);
    m_stack->addWidget(m_teamPage);
    m_stack->addWidget(m_battlePage);

    // 账号登入 → 主菜单
    connect(m_accountPage, &AccountPage::accountSelected, this, [this](const QString &) {
        switchTo(PageMenu);
    });

    // 菜单 → 开始对战（配完直接开打）
    connect(m_menuPage, &MenuPage::startBattle, this, [this]() {
        m_teamPage->refreshPokemonList(true);
        switchTo(PageTeamEdit);
    });

    // 菜单 → 编辑精灵（配完回菜单）
    connect(m_menuPage, &MenuPage::editTeam, this, [this]() {
        m_teamPage->refreshPokemonList(false);
        switchTo(PageTeamEdit);
    });

    // 菜单 → 读档
    connect(m_menuPage, &MenuPage::loadGame, this, [this]() {
        QString path = QFileDialog::getOpenFileName(
            this, "读取存档", "", "存档文件 (*.dat)");
        if (path.isEmpty()) return;

        if (GameEngine::instance().resume(path)) {
            m_menuPage->findChild<QComboBox*>()->setCurrentIndex(GameEngine::instance().difficulty);
            m_battlePage->setBattle(GameEngine::instance().currentBattle());
            switchTo(PageBattle);
        } else {
            QMessageBox::warning(this, "错误", "存档读取失败！");
        }
    });

    // 菜单 → 退出
    connect(m_menuPage, &MenuPage::quit, this, &QMainWindow::close);

    // 菜单 → 登出
    connect(m_menuPage, &MenuPage::logout, this, [this]() {
        m_accountPage->refreshAccountList();
        switchTo(PageAccount);
    });

    // 队伍编辑 → 开始对战
    connect(m_teamPage, &TeamEditPage::teamReady, this, [this]() {
        Battle *b = GameEngine::instance().startBattle();
        if (!b) {
            QMessageBox::warning(this, "错误", "请先选择3只宝可梦！");
            return;
        }
        m_battlePage->setBattle(b);
        switchTo(PageBattle);
    });

    // 队伍编辑 → 返回菜单
    connect(m_teamPage, &TeamEditPage::backToMenu, this, [this]() {
        switchTo(PageMenu);
    });

    // 对战 → 保存并退出
    connect(m_battlePage, &BattlePage::saveRequested, this, [this]() {
        QString path = QFileDialog::getSaveFileName(
            this, "保存存档", "save.dat", "存档文件 (*.dat)");
        if (path.isEmpty()) return;
        if (GameEngine::instance().saveGame(path))
            QMessageBox::information(this, "保存成功", "对战已保存！");
        else
            return void(QMessageBox::warning(this, "错误", "保存失败！"));
        switchTo(PageMenu);
    });

    // 对战结束 → 返回菜单
    connect(m_battlePage, &BattlePage::backToMenu, this, [this]() {
        auto data=GameEngine::instance().currentBattle()->report();
        if (!archiveMatch(data)) QMessageBox::warning(this,"战绩","写入失败，仍可查看本局统计。");
        if (showReview(this,data,true)) {
            m_teamPage->refreshPokemonList(true);
            switchTo(PageTeamEdit);
        } else switchTo(PageMenu);
    });

    m_accountPage->refreshAccountList();
    switchTo(PageAccount);
}

void MainWindow::switchTo(Page page)
{
    m_stack->setCurrentIndex(static_cast<int>(page));
}

#include "review.h"
#include "backend/game_engine.h"
#include <QComboBox>
#include "frontend/menupage.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>

MenuPage::MenuPage(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);

    // 标题
    auto *title = new QLabel("宝可梦对战模拟器");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 32px; font-weight: bold; color: #168578; margin-bottom: 5px;");
    layout->addWidget(title);

    auto *subtitle = new QLabel("Pokémon Battle Simulator");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("font-size: 16px; color: #666; margin-bottom: 10px;");
    layout->addWidget(subtitle);

    // 按钮样式
    QString btnStyle =
        "QPushButton {"
        "  font-size: 18px; padding: 12px 60px; margin: 3px;"
        "  background-color: #195c85; color: white; border: none; border-radius: 8px;"
        "}"
        "QPushButton:hover { background-color: #1E88E5; }"
        "QPushButton:pressed { background-color: #1565C0; }";

    auto difficulty=new QComboBox;
    difficulty->addItems({"入门  /  随机出招","标准  /  属性优先","挑战  /  战术评分"});
    difficulty->setCurrentIndex(1);
    difficulty->setStyleSheet("font-size:16px;padding:8px;min-width:200px;");
    layout->addWidget(difficulty,0,Qt::AlignCenter);
    connect(difficulty,&QComboBox::currentIndexChanged,this,[](int i){GameEngine::instance().difficulty=i;});
    m_btnStart = new QPushButton("开始对战");
    m_btnStart->setStyleSheet(btnStyle);
    layout->addWidget(m_btnStart, 0, Qt::AlignCenter);

    m_btnEdit = new QPushButton("编辑精灵");
    m_btnEdit->setStyleSheet(btnStyle);
    layout->addWidget(m_btnEdit, 0, Qt::AlignCenter);

    m_btnLoad = new QPushButton("读取存档");
    m_btnLoad->setStyleSheet(btnStyle);
    layout->addWidget(m_btnLoad, 0, Qt::AlignCenter);

    auto history=new QPushButton("战绩中心");
    history->setStyleSheet(btnStyle);
    layout->addWidget(history,0,Qt::AlignCenter);
    connect(history,&QPushButton::clicked,this,[this]{showHistory(this);});
    m_btnLogout = new QPushButton("登出账号");
    m_btnLogout->setStyleSheet(btnStyle);
    layout->addWidget(m_btnLogout, 0, Qt::AlignCenter);

    m_btnQuit = new QPushButton("退出游戏");
    m_btnQuit->setStyleSheet(btnStyle.replace("#195c85", "#EF5350")
                                  .replace("#1E88E5", "#168578")
                                  .replace("#1565C0", "#C62828"));
    layout->addWidget(m_btnQuit, 0, Qt::AlignCenter);

    connect(m_btnStart, &QPushButton::clicked, this, &MenuPage::startBattle);
    connect(m_btnEdit,  &QPushButton::clicked, this, &MenuPage::editTeam);
    connect(m_btnLoad,  &QPushButton::clicked, this, &MenuPage::loadGame);
    connect(m_btnLogout, &QPushButton::clicked, this, &MenuPage::logout);
    connect(m_btnQuit,  &QPushButton::clicked, this, &MenuPage::quit);
}

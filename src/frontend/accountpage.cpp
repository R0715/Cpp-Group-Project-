#include "review.h"
#include "frontend/accountpage.h"
#include "backend/game_engine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>

AccountPage::AccountPage(QWidget *parent)
    : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);

    auto *title = new QLabel("选择或创建训练家账号");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 24px; font-weight: bold; color: #E53935; margin-bottom: 20px;");
    layout->addWidget(title);

    // 账号列表
    auto *listBox = new QGroupBox("已有账号");
    auto *listLayout = new QVBoxLayout(listBox);
    m_accountList = new QListWidget();
    m_accountList->setMinimumSize(300, 150);
    m_accountList->setStyleSheet("font-size: 14px;");
    listLayout->addWidget(m_accountList);
    layout->addWidget(listBox, 0, Qt::AlignCenter);

    // 操作按钮
    auto *btnRow = new QHBoxLayout();
    m_btnLogin = new QPushButton("登入");
    m_btnLogin->setStyleSheet("font-size: 14px; padding: 8px 20px; background: #66BB6A; color: white; border-radius: 4px;");
    m_btnDelete = new QPushButton("删除账号");
    m_btnDelete->setStyleSheet("font-size: 14px; padding: 8px 20px; background: #EF5350; color: white; border-radius: 4px;");
    btnRow->addWidget(m_btnLogin);
    btnRow->addWidget(m_btnDelete);
    layout->addLayout(btnRow);

    // 创建新账号
    auto *createBox = new QGroupBox("创建新账号");
    auto *createLayout = new QHBoxLayout(createBox);
    m_nameEdit = new QLineEdit();
    m_nameEdit->setPlaceholderText("输入训练家名称");
    m_nameEdit->setMaxLength(12);
    m_nameEdit->setStyleSheet("font-size: 14px; padding: 6px;");
    m_btnCreate = new QPushButton("创建");
    m_btnCreate->setStyleSheet("font-size: 14px; padding: 8px 16px; background: #42A5F5; color: white; border-radius: 4px;");
    createLayout->addWidget(m_nameEdit);
    createLayout->addWidget(m_btnCreate);
    layout->addWidget(createBox);

    m_statusLabel = new QLabel("");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("color: #999;");
    layout->addWidget(m_statusLabel);

    // 信号
    connect(m_btnLogin, &QPushButton::clicked, this, &AccountPage::onLogin);
    connect(m_btnCreate, &QPushButton::clicked, this, &AccountPage::onCreate);
    connect(m_btnDelete, &QPushButton::clicked, this, &AccountPage::onDelete);
    connect(m_accountList, &QListWidget::itemDoubleClicked, this, &AccountPage::onLogin);
    connect(m_nameEdit, &QLineEdit::returnPressed, this, &AccountPage::onCreate);
}

void AccountPage::refreshAccountList()
{
    m_accountList->clear();
    QStringList accounts = GameEngine::instance().listAccounts();
    for (const auto &a : accounts)
        m_accountList->addItem(a);
    m_statusLabel->setText(QString("共 %1 个账号").arg(accounts.size()));
}

void AccountPage::onCreate()
{
    QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, "错误", "请输入账号名称！");
        return;
    }
    if (name.contains('/') || name.contains('\\')) {
        QMessageBox::warning(this, "错误", "名称不能包含特殊字符！");
        return;
    }
    if (GameEngine::instance().createAccount(name)) {
        m_nameEdit->clear();
        refreshAccountList();
    } else {
        QMessageBox::warning(this, "错误", "账号已存在！");
    }
}

void AccountPage::onDelete()
{
    auto *item = m_accountList->currentItem();
    if (!item) {
        QMessageBox::warning(this, "提示", "请先选择要删除的账号！");
        return;
    }
    QString name = item->text();
    auto reply = QMessageBox::question(this, "确认删除",
        QString("确定要删除账号「%1」吗？\n该账号的所有精灵配置和战绩将被清空！").arg(name));
    if (reply == QMessageBox::Yes) {
        if (!eraseHistory(name)) {
            QMessageBox::warning(this,"错误","无法清除战绩，已取消删除。");
            return;
        }
        GameEngine::instance().deleteAccount(name);
        refreshAccountList();
    }
}

void AccountPage::onLogin()
{
    auto *item = m_accountList->currentItem();
    if (!item) {
        QMessageBox::warning(this, "提示", "请先选择账号！");
        return;
    }
    QString name = item->text();
    GameEngine::instance().login(name);
    emit accountSelected(name);
}

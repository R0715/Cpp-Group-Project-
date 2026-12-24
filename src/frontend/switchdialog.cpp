#include "frontend/switchdialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QLabel>

SwitchDialog::SwitchDialog(const QVector<Pokemon> &pokemons, int activeIdx,
                           QWidget *parent, bool forced)
    : QDialog(parent), m_pokemons(pokemons), m_activeIdx(activeIdx)
{
    setWindowTitle("选择替换宝可梦");
    setMinimumSize(480, 360);
    setModal(true);

    auto *mainLayout = new QVBoxLayout(this);

    auto *title = new QLabel(forced
        ? "⚠ 必须选择一只替换上场的宝可梦！"
        : "请选择要换上场的宝可梦：");
    title->setStyleSheet(
        QString("font-size: 16px; font-weight: bold; margin-bottom: 10px; color: %1;")
            .arg(forced ? "#D32F2F" : "#333"));
    mainLayout->addWidget(title);

    // 3 个槽位（场上那只置灰不可选）
    auto *slotsLayout = new QHBoxLayout();
    for (int i = 0; i < 3; ++i) {
        auto *box = new QVBoxLayout();

        m_slotBtns[i] = new QPushButton();
        m_slotBtns[i]->setMinimumSize(130, 180);
        m_slotBtns[i]->setStyleSheet(
            "QPushButton { border: 2px solid #ccc; border-radius: 8px; background: #F5F5F5; font-size: 13px; }"
            "QPushButton:hover:enabled { border-color: #42A5F5; background: #E3F2FD; }"
            "QPushButton:disabled { background: #E0E0E0; color: #999; }");

        m_slotLabels[i] = new QLabel("");
        m_slotLabels[i]->setAlignment(Qt::AlignCenter);
        m_slotLabels[i]->setStyleSheet("font-size: 11px; color: #666;");

        box->addWidget(m_slotBtns[i]);
        box->addWidget(m_slotLabels[i]);
        slotsLayout->addLayout(box);

        connect(m_slotBtns[i], &QPushButton::clicked, this, [this, i]() {
            onSelect(i);
        });
    }
    mainLayout->addLayout(slotsLayout);

    // 确认 / 取消 按钮
    auto *btnLayout = new QHBoxLayout();
    m_btnConfirm = new QPushButton("确认换宠");
    m_btnConfirm->setEnabled(false);
    m_btnConfirm->setStyleSheet(
        "QPushButton { font-size: 14px; padding: 10px 30px; background: #66BB6A; color: white; border-radius: 6px; }"
        "QPushButton:hover:enabled { background: #43A047; }"
        "QPushButton:disabled { background: #BDBDBD; }");

    m_btnCancel = new QPushButton("取消");
    m_btnCancel->setStyleSheet(
        "QPushButton { font-size: 14px; padding: 10px 30px; background: #EF5350; color: white; border-radius: 6px; }"
        "QPushButton:hover { background: #E53935; }");

    btnLayout->addStretch();
    btnLayout->addWidget(m_btnConfirm);
    btnLayout->addWidget(m_btnCancel);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    if (forced) {
        m_btnCancel->hide();
        m_btnConfirm->setText("确认换宠");
        setWindowFlags(windowFlags() & ~Qt::WindowCloseButtonHint);  // 禁止关闭
    }

    connect(m_btnConfirm, &QPushButton::clicked, this, &SwitchDialog::onConfirm);
    connect(m_btnCancel,  &QPushButton::clicked, this, &SwitchDialog::onCancel);

    refreshSlots();
}

void SwitchDialog::refreshSlots()
{
    for (int i = 0; i < 3; ++i) {
        if (i >= m_pokemons.size()) {
            m_slotBtns[i]->setEnabled(false);
            m_slotLabels[i]->setText("空");
            continue;
        }

        const auto &p = m_pokemons[i];

        if (i == m_activeIdx) {
            // 当前场上
            m_slotBtns[i]->setText(
                QString("▲ 场上\n%1\nHP:%2/%3").arg(p.shownName()).arg(p.currentHP).arg(p.maxHP));
            m_slotBtns[i]->setEnabled(false);
            m_slotBtns[i]->setStyleSheet(
                "QPushButton { border: 2px solid #66BB6A; border-radius: 8px; background: #E8F5E9; font-size: 13px; }");

            QString typeText = p.type2 == "None"
                ? QString("属性：%1").arg(p.type1)
                : QString("属性：%1 / %2").arg(p.type1, p.type2);
            m_slotLabels[i]->setText(typeText);
        } else if (p.isFainted()) {
            // 已濒死
            m_slotBtns[i]->setText(
                QString("☠ %1\n[已濒死]").arg(p.shownName()));
            m_slotBtns[i]->setEnabled(false);
            m_slotBtns[i]->setStyleSheet(
                "QPushButton { border: 2px solid #EF9A9A; border-radius: 8px; background: #FFEBEE; font-size: 13px; color: #999; }");
            m_slotLabels[i]->setText("无法出战");
        } else {
            // 可选
            m_slotBtns[i]->setText(
                QString("%1\nHP: %2/%3").arg(p.shownName()).arg(p.currentHP).arg(p.maxHP));

            QString typeText = p.type2 == "None"
                ? QString("属性：%1").arg(p.type1)
                : QString("属性：%1 / %2").arg(p.type1, p.type2);

            QString statusText;
            switch (p.status) {
            case StatusCondition::Burn:     statusText = " | 烧伤"; break;
            case StatusCondition::Poison:   statusText = " | 中毒"; break;
            case StatusCondition::Toxic:    statusText = " | 剧毒"; break;
            case StatusCondition::Paralyze: statusText = " | 麻痹"; break;
            case StatusCondition::Sleep:    statusText = " | 睡眠"; break;
            case StatusCondition::Freeze:   statusText = " | 冰冻"; break;
            default: break;
            }
            m_slotLabels[i]->setText(typeText + statusText);

            bool isSelected = (m_selected == i);
            m_slotBtns[i]->setStyleSheet(
                isSelected
                    ? "QPushButton { border: 3px solid #42A5F5; border-radius: 8px; background: #BBDEFB; font-size: 13px; font-weight: bold; }"
                    : "QPushButton { border: 2px solid #BDBDBD; border-radius: 8px; background: #FAFAFA; font-size: 13px; }"
                    "QPushButton:hover:enabled { border-color: #42A5F5; background: #E3F2FD; }");
            m_slotBtns[i]->setEnabled(true);
        }
    }
}

void SwitchDialog::onSelect(int index)
{
    m_selected = index;
    m_btnConfirm->setEnabled(true);
    refreshSlots();
}

void SwitchDialog::onConfirm()
{
    if (m_selected < 0) return;
    accept();
}

void SwitchDialog::onCancel()
{
    m_selected = -1;
    reject();
}

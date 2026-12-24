#ifndef TEAMEDITPAGE_H
#define TEAMEDITPAGE_H

#include <QWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include "backend/pokemon.h"

class QListWidget;

/**
 * @brief 队伍编辑页面 —— 选择3只宝可梦并逐一配置
 *
 * 流程：选宠 → 性格 → 努力值 → 特性 → 技能 → 道具
 * 三只配完后 → 确认按钮 → 开始对战
 */
class TeamEditPage : public QWidget {
    Q_OBJECT

public:
    explicit TeamEditPage(QWidget *parent = nullptr);

    /** 刷新宝可梦列表
     * @param battleMode  true=配完开战, false=配完回菜单
     */
    void refreshPokemonList(bool battleMode = true);

    /** 设置模式 */
    void setBattleMode(bool battle) { m_battleMode = battle; }

signals:
    void teamReady();       // 队伍配置完毕，开始对战
    void backToMenu();      // 返回主菜单

private:
    bool m_battleMode = true;

private slots:
    void onPokemonSelected(int comboIndex);
    void onConfirmSlot();
    void onResetAll();
    void onStartBattle();

private:
    // 当前正在编辑第几只（0, 1, 2）
    int m_currentSlot = 0;
    // 已选宝可梦名（用于排除重复）
    QString m_selectedNames[3];
    // 3 个槽位的配置预览（可点击编辑）
    QPushButton *m_slotBtns[3];

    // 左侧：宝可梦列表
    QListWidget *m_pkmList;

    // 右侧：当前槽位配置区
    QComboBox *m_comboPokemon;   // 宝可梦选择
    QComboBox *m_comboNature;    // 性格选择（25种）
    QComboBox *m_comboAbility;   // 特性选择
    QComboBox *m_comboItem;      // 携带道具

    // 努力值
    QSpinBox *m_evHP, *m_evAtk, *m_evDef;
    QSpinBox *m_evSpA, *m_evSpD, *m_evSpe;
    QLabel *m_evRemLabel;

    // 技能选择（4个）
    QComboBox *m_moveSlots[4];
    QLabel *m_moveDescLabel;        // 选中技能的效果描述
    QLabel *m_itemDescLabel;        // 选中道具的效果描述

    // 种族值显示 & 精灵预览
    QLabel *m_labelBaseStats;
    QLabel *m_spritePreview;

    // 昵称
    QLineEdit *m_nicknameEdit;

    // 编辑已有槽位
    void editSlot(int slotIndex);
    void refreshSlotStyles();

    // 按钮
    QPushButton *m_btnConfirmSlot;
    QPushButton *m_btnStartBattle;
    QPushButton *m_btnReset;
    QPushButton *m_btnBack;

    void updateEVRemaining();
    void updateAbilityCombo(const Pokemon &pkm);
    void updateMoveCombos(const Pokemon &pkm);
};

#endif // TEAMEDITPAGE_H

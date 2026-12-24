#ifndef BATTLEPAGE_H
#define BATTLEPAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include <QProgressBar>
#include "backend/battle.h"

class Battle;

/**
 * @brief 对战页面 —— 3v3 对战主界面
 *
 * 显示双方场上精灵（HP条/状态/名称）
 * 提供技能选择按钮、换宠按钮
 * 日志区域显示回合信息
 */
class BattlePage : public QWidget {
    Q_OBJECT

public:
    explicit BattlePage(QWidget *parent = nullptr);

    /** 设置对战引擎并初始化 UI */
    void setBattle(Battle *battle);

    /** 战斗是否结束 */
    bool isBattleOver() const;

signals:
    void backToMenu();      // 对战结束 → 回主菜单
    void saveRequested();   // 保存并退出

private slots:
    void onMoveButton(int slot);
    void onSwitchButton();
    void onForfeit();
    void onSaveAndQuit();
    void onRoundExecuted();
    void onBattleEnded(BattleResult result);
    void onPlayerSwitchNeeded(bool forced);

private:
    Battle *m_battle = nullptr;

    // 我方
    QLabel *m_playerName;
    QLabel *m_playerPokemon;
    QLabel *m_playerSprite;
    QProgressBar *m_playerHPBar;
    QLabel *m_playerHPText;
    QLabel *m_playerStatus;
    QLabel *m_playerItem;

    // 对方
    QLabel *m_aiName;
    QLabel *m_aiPokemon;
    QLabel *m_aiSprite;
    QProgressBar *m_aiHPBar;
    QLabel *m_aiHPText;
    QLabel *m_aiStatus;
    QLabel *m_aiItem;

    // 我方场下精灵状态
    QLabel *m_benchSlots[3];

    // 对方队伍面板（仅已暴露的）
    QLabel *m_oppTeamSlots[3];

    // 能力变化面板
    QLabel *m_statStagesLabel;

    // 结果弹窗
    QLabel *m_resultOverlay = nullptr;

    // 操作区
    QPushButton *m_moveBtns[4];
    QPushButton *m_btnSwitch;
    QPushButton *m_btnForfeit;
    QPushButton *m_btnSave;

    // 日志
    QTextEdit *m_logView;

    // 暂存的玩家操作
    int m_pendingMoveSlot = -1;
    int m_pendingSwitchTo = -1;
    bool m_waitingForPlayer = false;

    void refreshUI();
    void refreshPokemonDisplay(const Pokemon &pkm, QLabel *nameLabel,
                                QLabel *spriteLabel, QLabel *statusLabel,
                                QProgressBar *hpBar, QLabel *hpText,
                                QLabel *itemLabel, bool isPlayer);
    void enableMoveButtons(bool enable);
    void refreshBattleLog();
    void showResult(BattleResult result);
};

#endif // BATTLEPAGE_H

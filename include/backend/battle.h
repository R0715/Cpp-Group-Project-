#include <QJsonArray>
#ifndef BATTLE_H
#define BATTLE_H

#include <QObject>
#include <QStringList>
#include "pokemon.h"
#include "move.h"
#include "trainer.h"

// ─────────────────────────────────────────────
// 天气枚举
// ─────────────────────────────────────────────
enum class Weather {
    None,
    Sun,        // 晴天：火×1.5 / 水×0.5
    Rain,       // 雨天：水×1.5 / 火×0.5
    Sandstorm,  // 沙暴：每回合扣非岩/钢/地面属性 1/16
    Hail        // 冰雹：每回合扣非冰属性 1/16
};

// ─────────────────────────────────────────────
// 战斗结果
// ─────────────────────────────────────────────
enum class BattleResult {
    Ongoing,        // 对战进行中
    PlayerWin,      // 玩家获胜
    AIWin,          // AI获胜
    PlayerForfeit   // 玩家投降
};

/**
 * @brief 对战引擎 —— 管理一场完整的 3v3 对战
 *
 * 职责：
 * - 回合流程控制
 * - 伤害/状态计算（委托给 Move 类）
 * - 天气/道具/状态回合收尾
 * - 濒死判定和强制换宠
 * - 胜负判定
 *
 * 发出信号供 UI 更新（集成 Qt 信号槽机制）
 */
class Battle : public QObject {
    Q_OBJECT

public:
    friend class GameEngine;
    QByteArray report() const;
    QJsonArray events;
    void recordMove(bool player, const Pokemon &actor, const Pokemon &target,
                    int before, int offset, QString move);
    void recordSwitch(bool player, const Pokemon &actor);
    Battle(QObject *parent = nullptr);

    /** 初始化对战 */
    void init(Player *player, AITrainer *ai, const class TypeChart *typeChart);

    /** 执行一回合：玩家选了技能后调用 */
    void executeRound(int playerMoveSlot, int playerSwitchTo = -1);

    /** 玩家投降 */
    void forfeit();

    /** 获取当前结果 */
    BattleResult result() const { return m_result; }

    /** 获取回合数 */
    int turnCount() const { return m_turnCount; }

    /** 获取战斗日志 */
    const QStringList &log() const { return m_log; }

    /** 获取天气 */
    Weather weather() const { return m_weather; }
    void setWeather(Weather w) { m_weather = w; m_weatherTurns = 5; }

    /** 被先手打死时跳过攻击 */
    bool m_targetReplaced = false;

    /** 玩家濒死后等待手动选宠 */
    bool m_waitingForPlayerSwitch = false;

    /** 使用U-turn后等待玩家换宠 */
    bool m_pendingSwitchAfterMove = false;
    bool m_needOpponentAttackAfterSwitch = false;
    int m_aiMoveSlotForResume = -1;

    /** 玩家选好换上的精灵后继续执行 */
    void resumeAfterSwitch(int switchToIndex);

    /** 获取指针 */
    Player *player() { return m_player; }
    AITrainer *ai() { return m_ai; }
    const TypeChart *typeChart() const { return m_typeChart; }

    /** 是否玩家先动（用于 UI 判定） */
    bool playerFirst() const { return m_playerFirst; }

signals:
    void roundExecuted();       // 一回合执行完毕
    void battleEnded(BattleResult result);
    void logUpdated(const QString &msg);
    void playerSwitchNeeded(bool forced);  // 中局需选换宠(forced=濒死强制, false=U-turn主动)

private:
    Player *m_player = nullptr;
    AITrainer *m_ai = nullptr;
    const TypeChart *m_typeChart = nullptr;

    int m_turnCount = 0;
    BattleResult m_result = BattleResult::Ongoing;
    QStringList m_log;

    Weather m_weather = Weather::None;
    int m_weatherTurns = 0;

    bool m_playerFirst = false;

    // ── 内部方法 ───────────────────────────────

    /** 判定双方速度 */
    void determineOrder(int playerPriority = 0, int aiPriority = 0);

    /** 执行单个招式 */
    void executeMove(Pokemon &user, Pokemon &target,
                     int moveSlot, bool isPlayer);

    /** 执行换宠 */
    void executeSwitch(Trainer &trainer, int newIndex,
                       bool isPlayer);

    /** 回合收尾：道具触发 + 状态伤害 + 天气伤害 */
    void endOfTurn();

    /** 濒死判定 */
    void checkFainted();

    /** 强制换宠（濒死后） */
    int forceSwitch(Trainer &trainer, bool isPlayer);

    /** 添加日志 */
    void addLog(const QString &msg);
};

#endif // BATTLE_H

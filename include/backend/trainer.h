#ifndef TRAINER_H
#define TRAINER_H

#include <QString>
#include <QVector>
#include <QSet>
#include "pokemon.h"

class Item;

/**
 * @brief 训练家基类 —— 管理队伍和战斗决策
 *
 * 子类 Player（玩家手动操作）、AITrainer（简单规则决策）
 * 多态由 decideAction() 虚函数体现
 */
class Trainer {
public:
    Trainer() = default;
    virtual ~Trainer() = default;

    /** 训练家类型 */
    virtual QString type() const = 0;

    QString name;
    QVector<Pokemon> team;      // 3只宝可梦队伍
    QVector<Item> bag;          // 道具列表（备用，本版本不使用消耗品）

    /** 当前场上宝可梦索引 */
    int activeIndex = 0;

    /** 已暴露的宝可梦索引（上场过的精灵对方可以看到） */
    QSet<int> revealedIndices;

    /** 获取当前宝可梦 */
    Pokemon *active();
    const Pokemon *active() const;

    /** 所有宝可梦是否全部濒死 */
    bool allFainted() const;

    /** 可战斗宝可梦数量 */
    int availableCount() const;

    /** 获取第一个存活宝可梦的索引 */
    int firstAvailable() const;

    /**
     * @brief 战斗决策（纯虚函数——多态核心）
     * @param opponentActive 对方场上宝可梦
     * @return 决策结果："move_0" ~ "move_3" 或 "switch_N"
     */
    virtual QString decideAction(const Pokemon &opponentActive) = 0;
};

// ─────────────────────────────────────────────
// 玩家（手动决策，实际战斗中由 UI 驱动）
// ─────────────────────────────────────────────
class Player : public Trainer {
public:
    QString type() const override { return "Player"; }

    /**
     * @brief 玩家决策——实际由 UI 信号驱动，此处留空
     * 对战 UI 直接调用对应技能/换宠，不通过此函数
     */
    QString decideAction(const Pokemon &opponentActive) override;
};

// ─────────────────────────────────────────────
// AI 训练家（简单规则决策）
// ─────────────────────────────────────────────
class AITrainer : public Trainer {
public:
    QString chooseAction(const Pokemon &target, class QRandomGenerator &random);
    int difficulty = 1;
    QString reason;
    QString type() const override { return "AI"; }

    /**
     * @brief AI 自动决策
     *
     * 策略：
     * 1. 70% 概率使用伤害技能（优先属性克制）
     * 2. 20% 概率使用变化技能
     * 3. 10% 概率换宠（HP < 30% 时优先考虑）
     */
    QString decideAction(const Pokemon &opponentActive) override;
};

#endif // TRAINER_H

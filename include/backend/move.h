#ifndef MOVE_H
#define MOVE_H

#include <QString>
#include <QJsonObject>
#include "pokemon.h"

// ─────────────────────────────────────────────
// 招式类别枚举
// ─────────────────────────────────────────────
enum class MoveCategory {
    Physical,   // 物理攻击
    Special,    // 特殊攻击
    Status      // 变化招式
};

// ─────────────────────────────────────────────
// 招式数据（从 JSON 加载的静态部分）
// ─────────────────────────────────────────────
struct MoveData {
    QString name;           // 内部名
    QString display;        // 显示名
    QString type;           // 属性
    MoveCategory category;  // 类别
    int power = 0;          // 威力
    int accuracy = 100;     // 命中率（0 = 必中）
    int maxPP = 0;          // 最大PP
    QString effect;         // 效果标识
    int effectChance = 0;   // 效果触发概率
    int priority = 0;       // 优先度

    static MoveData fromJson(const QJsonObject &json);
};

// ─────────────────────────────────────────────
// 招式基类（抽象）
// ─────────────────────────────────────────────
/**
 * @brief 招式抽象基类 —— 使用多态实现不同招式效果
 *
 * 子类：DamageMove、HealMove、StatusMove
 * 虚函数 execute() 执行招式具体逻辑
 */
class Move {
public:
    Move() = default;
    virtual ~Move() = default;

    /** 从数据构造招式 */
    static Move *createFromData(const MoveData &data);

    /** 执行招式
     * @param user   使用方
     * @param target 目标方
     * @param typeChart 属性克制表
     * @param log    输出战斗日志
     * @return 是否执行成功
     */
    virtual bool execute(Pokemon &user, Pokemon &target,
                         const class TypeChart &typeChart,
                         QStringList &log) = 0;

    /** 获取基础数据 */
    const MoveData &data() const { return m_data; }

    /** 招式属性 */
    QString type() const { return m_data.type; }

    /** 招式名称 */
    QString displayName() const { return m_data.display; }

    /** 招式类别 */
    MoveCategory category() const { return m_data.category; }

    /** 是否有足够的 PP */
    bool hasPP(int slotPP) const { return slotPP > 0; }

protected:
    MoveData m_data;

    /** 命中判定 */
    bool accuracyCheck(const Pokemon &user, const Pokemon &target,
                       QStringList &log) const;

    /** 暴击判定（基础 1/24，容易命中的招式 1/8） */
    bool criticalHitCheck(const Pokemon &user, bool highCrit) const;

    /** 伤害计算（标准宝可梦伤害公式） */
    int calcDamage(const Pokemon &user, const Pokemon &target,
                   const TypeChart &typeChart,
                   bool critical, QStringList &log) const;

    /** 获取阶段倍率 */
    static double stageMultiplier(int stage);
};

// ─────────────────────────────────────────────
// 伤害招式
// ─────────────────────────────────────────────
class DamageMove : public Move {
public:
    bool execute(Pokemon &user, Pokemon &target,
                 const TypeChart &typeChart,
                 QStringList &log) override;
};

// ─────────────────────────────────────────────
// 回复招式（回血）
// ─────────────────────────────────────────────
class HealMove : public Move {
public:
    bool execute(Pokemon &user, Pokemon &target,
                 const TypeChart &typeChart,
                 QStringList &log) override;
};

// ─────────────────────────────────────────────
// 变化招式（施加状态/能力提升）
// ─────────────────────────────────────────────
class StatusMove : public Move {
public:
    bool execute(Pokemon &user, Pokemon &target,
                 const TypeChart &typeChart,
                 QStringList &log) override;
};

#endif // MOVE_H

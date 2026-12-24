#ifndef ITEM_H
#define ITEM_H

#include <QString>
#include <QJsonObject>

/**
 * @brief 携带道具基类
 *
 * 对战前装备，战斗中自动生效。不同道具通过 effect 字段区分行为。
 * 子类：无（所有道具通过 effect 枚举区分，数据驱动）
 */
class Item {
public:
    Item() = default;

    static Item fromJson(const QJsonObject &json);

    // ── 基础属性 ───────────────────────────────
    QString name;           // 内部名（如 "Leftovers"）
    QString displayName;    // 显示名（如 "吃剩的东西"）
    QString effect;         // 效果标识
    double  value = 0.0;    // 效果数值
    QString description;    // 效果描述

    // ── 效果判定 ───────────────────────────────
    bool isNone() const { return name == "None"; }

    /** 是否修正攻击 */
    bool modifiesAtk() const { return effect == "choice_atk"; }

    /** 是否修正特攻 */
    bool modifiesSpA() const { return effect == "choice_spa"; }

    /** 是否修正速度 */
    bool modifiesSpe() const { return effect == "choice_spe"; }

    /** 是否修正招式威力 */
    bool modifiesPower() const { return effect == "power_boost" || effect == "type_boost"; }

    /** 是否锁定招式（讲究系列） */
    bool locksMove() const {
        return effect == "choice_atk" || effect == "choice_spa" || effect == "choice_spe";
    }

    /** 是否可承受致命一击（气势披带） */
    bool canEndure() const { return effect == "endure"; }

    /** 是否每回合回复 HP（剩饭） */
    bool healsPerTurn() const { return effect == "heal_per_turn"; }

    /** 是否是弱点保险 */
    bool isWeaknessPolicy() const { return effect == "weakness_boost"; }
};

#endif // ITEM_H

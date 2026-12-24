#ifndef POKEMON_H
#define POKEMON_H

#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>

struct MoveData;
class TypeChart;

// ─────────────────────────────────────────────
// 状态异常枚举
// ─────────────────────────────────────────────
enum class StatusCondition {
    None,
    Burn,      // 烧伤：每回合扣1/16 HP，物攻减半
    Poison,    // 中毒：每回合扣1/8 HP
    Toxic,     // 剧毒：每回合递增扣血
    Paralyze,  // 麻痹：25%概率不能动，速度减半
    Sleep,     // 睡眠：1-3回合不能动
    Freeze     // 冰冻：每回合20%概率解冻
};

// ─────────────────────────────────────────────
// 能力等级（-6 ~ +6）
// ─────────────────────────────────────────────
struct StatStages {
    int atk = 0;
    int def = 0;
    int spa = 0;
    int spd = 0;
    int spe = 0;

    double multiplier(const QString &stat) const;
    void reset() { atk = def = spa = spd = spe = 0; }
};

// ─────────────────────────────────────────────
// 努力值分配（玩家自定义）
// ─────────────────────────────────────────────
struct EffortValues {
    int hp  = 0;
    int atk = 0;
    int def = 0;
    int spa = 0;
    int spd = 0;
    int spe = 0;

    int total() const { return hp + atk + def + spa + spd + spe; }
    void reset() { hp = atk = def = spa = spd = spe = 0; }
};

// ─────────────────────────────────────────────
// 性格
// ─────────────────────────────────────────────
struct Nature {
    QString name;       // 性格名称（如 "Adamant"）
    QString display;    // 显示名称（如 "固执"）
    QString boostStat;  // 加成的能力（+10%）
    QString reduceStat; // 削弱的能力（-10%）

    bool isNeutral() const { return boostStat == reduceStat; }

    double modifier(const QString &stat) const {
        if (isNeutral()) return 1.0;  // 无修正性格
        if (stat == boostStat)  return 1.1;
        if (stat == reduceStat) return 0.9;
        return 1.0;
    }

    /** 在预定义 NATURES 数组中的索引 */
    int index() const;
};

// ─────────────────────────────────────────────
// 宝可梦技能槽位
// ─────────────────────────────────────────────
struct MoveSlot {
    QString moveName;
    int currentPP = 0;
};

// ─────────────────────────────────────────────
// 宝可梦核心类
// ─────────────────────────────────────────────
/**
 * @brief 宝可梦核心类（数据驱动，不按属性分子类）
 *
 * 每只宝可梦的属性（种族值、属性、特性等）从 pokemon_data.json 加载。
 * 战斗中的临时状态（HP、异常、能力等级）由本类的运行时成员维护。
 *
 * OOP 说明：
 * - 宝可梦之间的差异体现在数据上（种族值/属性/技能池），而非子类行为。
 * - 多态通过 Move 类的 execute() 虚函数体系实现。
 * - 属性克制通过 TypeChart 查表计算。
 */
class Pokemon {
public:
    Pokemon() = default;

    // ── 工厂方法：从 JSON 创建 ──────────────────
    static Pokemon fromJson(const QJsonObject &json);

    // ── 基础信息 ───────────────────────────────
    QString name;           // 内部名（如 "Charizard"）
    QString displayName;    // 显示名（如 "喷火龙"）
    QString nickname;       // 玩家自定义昵称（为空则用 displayName）

    /** 实际显示名：有昵称用昵称，否则用原名 */
    QString shownName() const { return nickname.isEmpty() ? displayName : nickname; }
    QString type1;          // 属性1
    QString type2;          // 属性2（可能为 "None"）
    int level = 50;         // 固定50级

    // ── 种族值（固定）───────────────────────────
    int baseHP  = 0;
    int baseAtk = 0;
    int baseDef = 0;
    int baseSpA = 0;
    int baseSpD = 0;
    int baseSpe = 0;

    // ── 个体值（全部固定31）────────────────────
    static constexpr int IV = 31;

    // ── 玩家配置 ───────────────────────────────
    EffortValues evs;       // 努力值分配（0-252 每项，合计 ≤510）
    Nature nature;          // 性格
    int abilityIndex = 0;   // 选择的特性序号
    MoveSlot moves[4];      // 选择的4个技能
    int heldItemIndex = 0;  // 携带道具序号（0 = 无道具）

    // ── 运行时战斗状态 ─────────────────────────
    int currentHP = 0;
    int maxHP = 0;
    StatusCondition status = StatusCondition::None;
    int sleepTurns = 0;         // 剩余睡眠回合
    int toxicCounter = 0;       // 剧毒计数
    StatStages stages;          // 能力等级
    bool confused = false;      // 混乱状态
    int confuseTurns = 0;
    bool choiceLocked = false;  // 讲究系列道具锁定
    QString choiceMove;         // 锁定的招式名
    bool focusSashUsed = false; // 气势披带是否已消耗
    bool protectUsed = false;   // 本回合是否使用了守住
    int protectStreak = 0;      // 连续守住次数（用于成功率递减）
    bool charging = false;      // 正在蓄力（日光束等）
    QString chargingMove;       // 蓄力中的招式名
    bool flinched = false;      // 本回合畏缩（跳过行动）
    bool leechSeeded = false;   // 被寄生种子寄生
    bool itemRevealed = false;  // 道具是否已暴露给对手
    int outrageTurns = 0;       // 逆鳞剩余回合（0=未锁定）
    QString outrageMove;        // 锁定的招式名

    // ── 技能/特性/道具定义 ──────────────────────
    QVector<QString> learnableMoves;    // 可学技能列表

    struct AbilityInfo {
        QString name;
        QString display;
        QString description;
        bool isHidden = false;
    };
    QVector<AbilityInfo> abilities;     // 可选特性

    // ── 能力计算 ───────────────────────────────
    /** 计算最终 HP 值 */
    int calcHP() const;

    /** 计算最终攻击值（含性格/努力值/能力等级/道具修正） */
    int calcAtk() const;

    /** 计算最终防御值 */
    int calcDef() const;

    /** 计算最终特攻值 */
    int calcSpA() const;

    /** 计算最终特防值 */
    int calcSpD() const;

    /** 计算最终速度值（含麻痹减速） */
    int calcSpe() const;

    /** 按名称获取能力值 */
    int getStat(const QString &stat) const;

    /** 重新计算所有面板值 */
    void recalcStats();

    // ── 战斗操作 ───────────────────────────────
    /** 承受伤害 */
    void takeDamage(int damage);

    /** 回复 HP */
    void healHP(int amount);

    /** 是否濒死 */
    bool isFainted() const { return currentHP <= 0; }

    /** HP 百分比 */
    double hpPercent() const { return maxHP > 0 ? (double)currentHP / maxHP : 0.0; }

    /** 重置战斗状态（用于新的单场战斗） */
    void resetBattleState();
};

// ─────────────────────────────────────────────
// 性格预定义（25种）
// ─────────────────────────────────────────────
extern const QVector<Nature> NATURES;

// ─────────────────────────────────────────────
// 努力值上限
// ─────────────────────────────────────────────
constexpr int EV_SINGLE_MAX  = 252;
constexpr int EV_TOTAL_MAX   = 510;

#endif // POKEMON_H

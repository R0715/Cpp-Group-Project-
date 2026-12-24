#include "backend/move.h"
#include "backend/type_chart.h"
#include <cmath>
#include <QJsonObject>
#include <QRandomGenerator>

// ─────────────────────────────────────────────
// 属性免疫判定
// ─────────────────────────────────────────────
static bool immuneToStatus(const Pokemon &pkm, StatusCondition status)
{
    QString t1 = pkm.type1, t2 = pkm.type2;
    switch (status) {
    case StatusCondition::Burn:     return t1 == "Fire" || t2 == "Fire";
    case StatusCondition::Paralyze: return t1 == "Electric" || t2 == "Electric";
    case StatusCondition::Poison:
    case StatusCondition::Toxic:    return t1 == "Poison" || t2 == "Poison"
                                         || t1 == "Steel" || t2 == "Steel";
    case StatusCondition::Freeze:   return t1 == "Ice" || t2 == "Ice";
    default: return false;
    }
}

// ─────────────────────────────────────────────
// MoveData
// ─────────────────────────────────────────────
MoveData MoveData::fromJson(const QJsonObject &json)
{
    MoveData md;
    md.name      = json["name"].toString();
    md.display   = json["display"].toString();
    md.type      = json["type"].toString();
    QString cat  = json["category"].toString();
    if (cat == "Physical") md.category = MoveCategory::Physical;
    else if (cat == "Special") md.category = MoveCategory::Special;
    else md.category = MoveCategory::Status;
    md.power     = json["power"].toInt();
    md.accuracy  = json["accuracy"].toInt();
    md.maxPP     = json["pp"].toInt();
    md.effect    = json["effect"].toString();
    md.effectChance = json["effectChance"].toInt();
    md.priority  = json["priority"].toInt();
    return md;
}

// ─────────────────────────────────────────────
// Move 工厂
// ─────────────────────────────────────────────
Move *Move::createFromData(const MoveData &data)
{
    Move *m = nullptr;
    switch (data.category) {
    case MoveCategory::Physical:
    case MoveCategory::Special:
        m = new DamageMove();
        break;
    case MoveCategory::Status:
        // 根据效果判断是 HealMove 还是 StatusMove
        if (data.effect == "heal_half" || data.effect == "heal_variable" || data.effect == "drain")
            m = new HealMove();
        else
            m = new StatusMove();
        break;
    }
    if (m) m->m_data = data;
    return m;
}

// ─────────────────────────────────────────────
// 命中判定
// ─────────────────────────────────────────────
bool Move::accuracyCheck(const Pokemon &user, const Pokemon &target,
                          QStringList &log) const
{
    if (m_data.accuracy == 0) return true; // 必中
    int roll = QRandomGenerator::global()->bounded(1, 101);
    if (roll > m_data.accuracy) {
        log.append(QString("%1 的 %2 没有命中！").arg(user.shownName(), m_data.display));
        return false;
    }
    return true;
}

// ─────────────────────────────────────────────
// 暴击判定
// ─────────────────────────────────────────────
bool Move::criticalHitCheck(const Pokemon &user, bool highCrit) const
{
    int stage = highCrit ? 1 : 0;  // 容易命中要害的招式 +1 阶段
    double prob = 0.0;
    switch (stage) {
    case 0: prob = 1.0 / 24.0; break;
    case 1: prob = 1.0 / 8.0;  break;
    case 2: prob = 1.0 / 2.0;  break;
    default: prob = 1.0;       break;
    }
    double roll = QRandomGenerator::global()->generateDouble();
    return roll < prob;
}

// ─────────────────────────────────────────────
// 伤害计算
// ─────────────────────────────────────────────
int Move::calcDamage(const Pokemon &user, const Pokemon &target,
                      const TypeChart &typeChart,
                      bool critical, QStringList &log) const
{
    Q_UNUSED(log);  // 日志在 DamageMove::execute 中统一处理

    // 基础伤害
    int atkVal = 0, defVal = 0;
    if (m_data.category == MoveCategory::Physical) {
        atkVal = user.calcAtk();
        defVal = target.calcDef();
        // 烧伤时物攻减半
        if (user.status == StatusCondition::Burn)
            atkVal /= 2;
    } else if (m_data.effect == "phys_def") {
        // 精神冲击类：用特攻计算，但打对方物防
        atkVal = user.calcSpA();
        defVal = target.calcDef();
    } else {
        atkVal = user.calcSpA();
        defVal = target.calcSpD();
    }

    int level = user.level;
    int power = m_data.power;

    // 伤害公式（宝可梦标准）
    int damage = (int)((((2.0 * level + 10.0) / 250.0) * (double)atkVal / defVal * power) + 2.0);

    // 祸不单行：对手异常状态时威力翻倍
    if (m_data.effect == "hex" && target.status != StatusCondition::None) {
        damage *= 2;
        log.append("对手处于异常状态，威力翻倍！");
    }

    // 属性加成
    double typeMult = typeChart.getMultiplier(m_data.type, target.type1, target.type2);

    // 属性一致加成（STAB）
    double stab = (m_data.type == user.type1 || m_data.type == user.type2) ? 1.5 : 1.0;

    // 随机系数 0.85 ~ 1.0
    double random = 0.85 + QRandomGenerator::global()->generateDouble() * 0.15;

    // 暴击
    double critMult = critical ? 1.5 : 1.0;

    // 最终伤害
    damage = (int)(damage * typeMult * stab * random * critMult);
    if (damage < 1) damage = 1;
    return damage;
}

// ─────────────────────────────────────────────
// 阶段倍率
// ─────────────────────────────────────────────
double Move::stageMultiplier(int stage)
{
    if (stage >= 0) return (2.0 + stage) / 2.0;
    return 2.0 / (2.0 - stage);
}

// ─────────────────────────────────────────────
// DamageMove::execute
// ─────────────────────────────────────────────
bool DamageMove::execute(Pokemon &user, Pokemon &target,
                          const TypeChart &typeChart,
                          QStringList &log)
{
    // 属性免疫判定
    double typeMult = typeChart.getMultiplier(m_data.type, target.type1, target.type2);
    if (typeMult == 0.0) {
        log.append(QString("%1 对 %2 使用了 %3，没有效果！")
                       .arg(user.shownName(), target.shownName(), m_data.display));
        return false;
    }

    // 命中判定
    if (!accuracyCheck(user, target, log))
        return false;

    // 暴击判定
    bool highCrit = (m_data.effect == "crit_boost");
    bool critical = criticalHitCheck(user, highCrit);

    // 计算伤害
    int damage = calcDamage(user, target, typeChart, critical, log);

    target.takeDamage(damage);

    // ── 日志：格式为 "X 对 Y 使用了 Z！"（不显示伤害数字）──
    QString baseMsg = QString("%1 对 %2 使用了 %3！")
                          .arg(user.shownName(), target.shownName(), m_data.display);
    log.append(baseMsg);

    // ── 仅在有克制/抵抗/会心时追加额外描述 ──
    if (typeMult >= 2.0)
        log.append("效果拔群！");
    else if (typeMult < 1.0 && typeMult > 0.0)
        log.append("收效甚微……");

    if (critical)
        log.append("会心一击！");

    // ── 招式追加效果 ──
    bool effectHappened = QRandomGenerator::global()->bounded(1, 101) <= m_data.effectChance;
    if (effectHappened) {
        if (m_data.effect == "burn" && target.status == StatusCondition::None) {
            if (!immuneToStatus(target, StatusCondition::Burn)) {
                target.status = StatusCondition::Burn;
                log.append(QString("%1 烧伤了！").arg(target.shownName()));
            } else {
                log.append(QString("%1 的 火属性 使其免疫了烧伤！").arg(target.shownName()));
            }
        } else if (m_data.effect == "paralyze" && target.status == StatusCondition::None) {
            if (!immuneToStatus(target, StatusCondition::Paralyze)) {
                target.status = StatusCondition::Paralyze;
                log.append(QString("%1 麻痹了！").arg(target.shownName()));
            } else {
                log.append(QString("%1 的 电属性 使其免疫了麻痹！").arg(target.shownName()));
            }
        } else if (m_data.effect == "freeze" && target.status == StatusCondition::None) {
            if (!immuneToStatus(target, StatusCondition::Freeze)) {
                target.status = StatusCondition::Freeze;
                log.append(QString("%1 冻住了！").arg(target.shownName()));
            } else {
                log.append(QString("%1 的 冰属性 使其免疫了冰冻！").arg(target.shownName()));
            }
        } else if (m_data.effect == "poison" && target.status == StatusCondition::None) {
            if (!immuneToStatus(target, StatusCondition::Poison)) {
                target.status = StatusCondition::Poison;
                log.append(QString("%1 中毒了！").arg(target.shownName()));
            } else {
                log.append(QString("%1 免疫了中毒！").arg(target.shownName()));
            }
        } else if (m_data.effect == "flinch") {
            target.flinched = true;
            log.append(QString("%1 畏缩了！").arg(target.shownName()));
        } else if (m_data.effect == "def_down" && target.stages.def > -6) {
            target.stages.def--;
            log.append(QString("%1 的防御降低了！").arg(target.shownName()));
        } else if (m_data.effect == "spdef_down" && target.stages.spd > -6) {
            target.stages.spd--;
            log.append(QString("%1 的特防降低了！").arg(target.shownName()));
        } else if (m_data.effect == "spa_down" && target.stages.spa > -6) {
            target.stages.spa--;
            log.append(QString("%1 的特攻降低了！").arg(target.shownName()));
        } else if (m_data.effect == "atk_down" && target.stages.atk > -6) {
            target.stages.atk--;
            log.append(QString("%1 的攻击降低了！").arg(target.shownName()));
        } else if (m_data.effect == "atk_up" && user.stages.atk < 6) {
            user.stages.atk++;
            log.append(QString("%1 的攻击提升了！").arg(user.shownName()));
        } else if (m_data.effect == "recoil") {
            int recoil = damage * m_data.effectChance / 100;
            user.takeDamage(recoil);
            log.append(QString("%1 受到了反作用伤害！").arg(user.shownName()));
        } else if (m_data.effect == "drain") {
            // effectChance 表示吸取比例（如50表示吸取伤害的50%）
            int heal = damage * m_data.effectChance / 100;
            if (heal < 1) heal = 1;
            user.healHP(heal);
            log.append(QString("%1 吸取了 HP！").arg(user.shownName()));
        } else if (m_data.effect == "atk_up2") {
            user.stages.atk = std::min(user.stages.atk + 2, 6);
            log.append(QString("%1 的攻击大幅提升了！").arg(user.shownName()));
        } else if (m_data.effect == "def_up") {
            user.stages.def = std::min(user.stages.def + 1, 6);
            log.append(QString("%1 的防御提升了！").arg(user.shownName()));
        } else if (m_data.effect == "self_defsdef_down") {
            user.stages.def = std::max(user.stages.def - 1, -6);
            user.stages.spd = std::max(user.stages.spd - 1, -6);
            log.append(QString("%1 的防御和特防降低了！").arg(user.shownName()));
        } else if (m_data.effect == "self_spa_down2") {
            user.stages.spa = std::max(user.stages.spa - 2, -6);
            log.append(QString("%1 的特攻大幅降低了！").arg(user.shownName()));
        }
    }

    return true;
}

// ─────────────────────────────────────────────
// HealMove::execute
// ─────────────────────────────────────────────
bool HealMove::execute(Pokemon &user, Pokemon &target,
                        const TypeChart &typeChart,
                        QStringList &log)
{
    Q_UNUSED(typeChart);

    if (m_data.effect == "heal_half") {
        int heal = user.maxHP / 2;
        user.healHP(heal);
        log.append(QString("%1 对 %2 使用了 %3，回复了 HP！")
                       .arg(user.shownName(), target.shownName(), m_data.display));
    } else if (m_data.effect == "heal_variable") {
        int heal = user.maxHP / 4;
        user.healHP(heal);
        log.append(QString("%1 对 %2 使用了 %3，回复了 HP！")
                       .arg(user.shownName(), target.shownName(), m_data.display));
    } else if (m_data.effect == "drain") {
        int heal = user.maxHP / 2;
        user.healHP(heal);
        log.append(QString("%1 对 %2 使用了 %3，回复了 HP！")
                       .arg(user.shownName(), target.shownName(), m_data.display));
    }

    return true;
}

// ─────────────────────────────────────────────
// StatusMove::execute
// ─────────────────────────────────────────────
bool StatusMove::execute(Pokemon &user, Pokemon &target,
                          const TypeChart &typeChart,
                          QStringList &log)
{
    Q_UNUSED(typeChart);

    // 部分变化技需要命中判定
    if (m_data.accuracy > 0) {
        if (!accuracyCheck(user, target, log))
            return false;
    }

    log.append(QString("%1 对 %2 使用了 %3！")
                   .arg(user.shownName(), target.shownName(), m_data.display));

    QString eff = m_data.effect;

    if (eff == "burn_target") {
        if (!immuneToStatus(target, StatusCondition::Burn)) {
            target.status = StatusCondition::Burn;
            log.append(QString("%1 烧伤了！").arg(target.shownName()));
        } else {
            log.append(QString("%1 的 火属性 使其免疫了烧伤！").arg(target.shownName()));
        }
    } else if (eff == "paralyze_target") {
        if (!immuneToStatus(target, StatusCondition::Paralyze)) {
            target.status = StatusCondition::Paralyze;
            log.append(QString("%1 麻痹了！").arg(target.shownName()));
        } else {
            log.append(QString("%1 的 电属性 使其免疫了麻痹！").arg(target.shownName()));
        }
    } else if (eff == "sleep_target") {
        // 草系免疫粉末类招式
        if (target.type1 == "Grass" || target.type2 == "Grass") {
            log.append(QString("%1 的 草属性 使其免疫了催眠粉！").arg(target.shownName()));
        } else {
            target.status = StatusCondition::Sleep;
            target.sleepTurns = QRandomGenerator::global()->bounded(1, 4);
            log.append(QString("%1 睡着了！").arg(target.shownName()));
        }
    } else if (eff == "toxic_target") {
        if (!immuneToStatus(target, StatusCondition::Toxic)) {
            target.status = StatusCondition::Toxic;
            target.toxicCounter = 0;
            log.append(QString("%1 中了剧毒！").arg(target.shownName()));
        } else {
            log.append(QString("%1 免疫了剧毒！").arg(target.shownName()));
        }
    } else if (eff == "atk_up2") {
        user.stages.atk = std::min(user.stages.atk + 2, 6);
        log.append(QString("%1 的攻击大幅提升了！").arg(user.shownName()));
    } else if (eff == "spa_up2") {
        user.stages.spa = std::min(user.stages.spa + 2, 6);
        log.append(QString("%1 的特攻大幅提升了！").arg(user.shownName()));
    } else if (eff == "atkspe_up") {
        user.stages.atk = std::min(user.stages.atk + 1, 6);
        user.stages.spe = std::min(user.stages.spe + 1, 6);
        log.append(QString("%1 的攻击和速度提升了！").arg(user.shownName()));
    } else if (eff == "spasdef_up") {
        user.stages.spa = std::min(user.stages.spa + 1, 6);
        user.stages.spd = std::min(user.stages.spd + 1, 6);
        log.append(QString("%1 的特攻和特防提升了！").arg(user.shownName()));
    } else if (eff == "atkdef_up") {
        user.stages.atk = std::min(user.stages.atk + 1, 6);
        user.stages.def = std::min(user.stages.def + 1, 6);
    } else if (eff == "quiver_dance") {
        user.stages.spa = std::min(user.stages.spa + 1, 6);
        user.stages.spd = std::min(user.stages.spd + 1, 6);
        user.stages.spe = std::min(user.stages.spe + 1, 6);
        log.append(QString("%1 的特攻、特防和速度提升了！").arg(user.shownName()));
    } else if (eff == "protect") {
        // 连续使用成功率递减：1, 1/3, 1/9...
        double successRate = 1.0;
        for (int i = 0; i < user.protectStreak; ++i) successRate /= 3.0;
        double roll = QRandomGenerator::global()->generateDouble();
        if (roll < successRate) {
            user.protectUsed = true;
            user.protectStreak++;
            log.append(QString("%1 保护了自己！").arg(user.shownName()));
        } else {
            user.protectStreak = 0;
            log.append(QString("%1 的守住失败了！").arg(user.shownName()));
        }
    } else if (eff == "self_defsdef_down") {
        user.stages.def = std::max(user.stages.def - 1, -6);
        user.stages.spd = std::max(user.stages.spd - 1, -6);
        log.append(QString("%1 的防御和特防降低了！").arg(user.shownName()));
    } else if (eff == "self_spa_down2") {
        user.stages.spa = std::max(user.stages.spa - 2, -6);
        log.append(QString("%1 的特攻大幅降低了！").arg(user.shownName()));
    } else if (eff == "rain") {
        log.append("开始下雨了！");
    } else if (eff == "stealth_rock" || eff == "toxic_spikes" || eff == "aurora_veil") {
        log.append(QString("%1 设置了场地效果！").arg(user.shownName()));
    } else if (eff == "substitute") {
        log.append(QString("%1 制造了替身！").arg(user.shownName()));
    } else if (eff == "leech_seed") {
        target.leechSeeded = true;
        log.append(QString("在 %1 身上种下了寄生种子！").arg(target.shownName()));
    } else if (eff == "switch") {
        log.append(QString("%1 使用了急速折返！").arg(user.shownName()));
    } else if (eff == "hex") {
        if (target.status != StatusCondition::None) {
            log.append("对异常状态的对手威力翻倍！");
        }
    } else if (eff == "knock_off") {
        log.append(QString("拍落了 %1 的道具！").arg(target.shownName()));
    } else if (eff == "crit_boost") {
        log.append("容易命中要害！");
    } else if (eff == "never_miss") {
        // 必中技，无需额外处理
    }

    return true;
}

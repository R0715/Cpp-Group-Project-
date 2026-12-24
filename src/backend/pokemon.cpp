#include "backend/pokemon.h"
#include "backend/game_engine.h"
#include <cmath>
#include <algorithm>

// ─────────────────────────────────────────────
// StatStages
// ─────────────────────────────────────────────
double StatStages::multiplier(const QString &stat) const
{
    int stage = 0;
    if (stat == "atk")      stage = atk;
    else if (stat == "def") stage = def;
    else if (stat == "spa") stage = spa;
    else if (stat == "spd") stage = spd;
    else if (stat == "spe") stage = spe;
    else return 1.0;

    // 阶段倍率公式：正阶段 (2+stage)/2，负阶段 2/(2-stage)
    if (stage >= 0)
        return (2.0 + stage) / 2.0;
    else
        return 2.0 / (2.0 - stage);
}

int Nature::index() const
{
    for (int i = 0; i < NATURES.size(); ++i)
        if (NATURES[i].name == name) return i;
    return 0;
}

// ─────────────────────────────────────────────
// 25种性格预定义
// ─────────────────────────────────────────────
const QVector<Nature> NATURES = {
    {"Hardy",   "勤奋",  "atk", "atk"},
    {"Lonely",  "怕寂寞", "atk", "def"},
    {"Adamant", "固执",  "atk", "spa"},
    {"Naughty", "顽皮",  "atk", "spd"},
    {"Brave",   "勇敢",  "atk", "spe"},
    {"Bold",    "大胆",  "def", "atk"},
    {"Docile",  "坦率",  "def", "def"},
    {"Impish",  "淘气",  "def", "spa"},
    {"Lax",     "乐天",  "def", "spd"},
    {"Relaxed", "悠闲",  "def", "spe"},
    {"Modest",  "内敛",  "spa", "atk"},
    {"Mild",    "慢吞吞", "spa", "def"},
    {"Bashful", "害羞",  "spa", "spa"},
    {"Rash",    "马虎",  "spa", "spd"},
    {"Quiet",   "冷静",  "spa", "spe"},
    {"Calm",    "温和",  "spd", "atk"},
    {"Gentle",  "温顺",  "spd", "def"},
    {"Careful", "慎重",  "spd", "spa"},
    {"Quirky",  "浮躁",  "spd", "spd"},
    {"Sassy",   "自大",  "spd", "spe"},
    {"Timid",   "胆小",  "spe", "atk"},
    {"Hasty",   "急躁",  "spe", "def"},
    {"Jolly",   "爽朗",  "spe", "spa"},
    {"Naive",   "天真",  "spe", "spd"},
    {"Serious", "认真",  "spe", "spe"}
};

// ─────────────────────────────────────────────
// Pokemon 工厂方法
// ─────────────────────────────────────────────
Pokemon Pokemon::fromJson(const QJsonObject &json)
{
    Pokemon p;
    p.name        = json["name"].toString();
    p.displayName = json["display"].toString();
    p.type1       = json["type1"].toString();
    p.type2       = json["type2"].toString();
    p.baseHP      = json["hp"].toInt();
    p.baseAtk     = json["atk"].toInt();
    p.baseDef     = json["def"].toInt();
    p.baseSpA     = json["spa"].toInt();
    p.baseSpD     = json["spd"].toInt();
    p.baseSpe     = json["spe"].toInt();

    // 加载可学技能列表
    QJsonArray moveArr = json["moves"].toArray();
    for (const auto &m : moveArr)
        p.learnableMoves.append(m.toString());

    // 加载特性列表
    QJsonArray abArr = json["abilities"].toArray();
    for (const auto &a : abArr) {
        QJsonObject ab = a.toObject();
        Pokemon::AbilityInfo info;
        info.name        = ab["name"].toString();
        info.display     = ab["display"].toString();
        info.description = ab["description"].toString();
        info.isHidden    = ab["hidden"].toBool(false);
        p.abilities.append(info);
    }

    // 默认性格
    p.nature = NATURES[0];
    p.recalcStats();
    p.currentHP = p.maxHP;
    p.status = StatusCondition::None;

    return p;
}

// ─────────────────────────────────────────────
// 能力计算（50级，个体值31，含努力值+性格）
// ─────────────────────────────────────────────
int Pokemon::calcHP() const
{
    int raw = ((baseHP * 2 + IV + evs.hp / 4) * level) / 100 + level + 10;
    return raw;
}

int Pokemon::calcAtk() const
{
    int raw = (int)(((baseAtk * 2 + IV + evs.atk / 4) * level) / 100 + 5);
    raw = (int)(raw * nature.modifier("atk"));
    raw = (int)(raw * stages.multiplier("atk"));
    // 讲究头带
    if (heldItemIndex > 0) {
        const Item &item = GameEngine::instance().getItem(heldItemIndex);
        if (item.modifiesAtk()) raw = (int)(raw * item.value);
    }
    return raw;
}

int Pokemon::calcDef() const
{
    int raw = (int)(((baseDef * 2 + IV + evs.def / 4) * level) / 100 + 5);
    raw = (int)(raw * nature.modifier("def"));
    raw = (int)(raw * stages.multiplier("def"));
    return raw;
}

int Pokemon::calcSpA() const
{
    int raw = (int)(((baseSpA * 2 + IV + evs.spa / 4) * level) / 100 + 5);
    raw = (int)(raw * nature.modifier("spa"));
    raw = (int)(raw * stages.multiplier("spa"));
    // 讲究眼镜
    if (heldItemIndex > 0) {
        const Item &item = GameEngine::instance().getItem(heldItemIndex);
        if (item.modifiesSpA()) raw = (int)(raw * item.value);
    }
    return raw;
}

int Pokemon::calcSpD() const
{
    int raw = (int)(((baseSpD * 2 + IV + evs.spd / 4) * level) / 100 + 5);
    raw = (int)(raw * nature.modifier("spd"));
    raw = (int)(raw * stages.multiplier("spd"));
    return raw;
}

int Pokemon::calcSpe() const
{
    int raw = (int)(((baseSpe * 2 + IV + evs.spe / 4) * level) / 100 + 5);
    raw = (int)(raw * nature.modifier("spe"));
    raw = (int)(raw * stages.multiplier("spe"));
    // 麻痹减速 50%
    if (status == StatusCondition::Paralyze)
        raw = raw / 2;
    // 讲究围巾
    if (heldItemIndex > 0) {
        const Item &item = GameEngine::instance().getItem(heldItemIndex);
        if (item.modifiesSpe()) raw = (int)(raw * item.value);
    }
    return raw;
}

int Pokemon::getStat(const QString &stat) const
{
    if (stat == "hp")  return calcHP();
    if (stat == "atk") return calcAtk();
    if (stat == "def") return calcDef();
    if (stat == "spa") return calcSpA();
    if (stat == "spd") return calcSpD();
    if (stat == "spe") return calcSpe();
    return 0;
}

void Pokemon::recalcStats()
{
    maxHP = calcHP();
    if (currentHP > maxHP) currentHP = maxHP;
}

void Pokemon::takeDamage(int damage)
{
    currentHP -= damage;
    if (currentHP < 0) currentHP = 0;
}

void Pokemon::healHP(int amount)
{
    currentHP += amount;
    if (currentHP > maxHP) currentHP = maxHP;
}

void Pokemon::resetBattleState()
{
    currentHP = maxHP;
    status = StatusCondition::None;
    sleepTurns = 0;
    toxicCounter = 0;
    stages.reset();
    confused = false;
    confuseTurns = 0;
    choiceLocked = false;
    choiceMove.clear();
    focusSashUsed = false;
    protectUsed = false;
    protectStreak = 0;
    charging = false;
    chargingMove.clear();
    flinched = false;
    leechSeeded = false;
    itemRevealed = false;
    toxicCounter = 0;
    outrageTurns = 0;
    outrageMove.clear();
}

#include <QStandardPaths>
#include <QCryptographicHash>
#include <QSaveFile>
#include "backend/game_engine.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDataStream>
#include <QRandomGenerator>

// ─────────────────────────────────────────────
// 单例
// ─────────────────────────────────────────────
GameEngine &GameEngine::instance()
{
    static GameEngine engine;
    return engine;
}

// ─────────────────────────────────────────────
// 数据加载
// ─────────────────────────────────────────────
bool GameEngine::loadAllData()
{
    // 尝试多个可能的资源路径
    QStringList searchPaths;
    searchPaths << "resources/"
                << "../resources/"
                << QCoreApplication::applicationDirPath() + "/resources/"
                << QCoreApplication::applicationDirPath() + "/../resources/";

    QString resPath;
    for (const auto &p : searchPaths) {
        if (QFile::exists(p + "type_chart.json")) {
            resPath = p;
            break;
        }
    }
    if (resPath.isEmpty()) {
        emit dataLoadFailed("找不到资源目录 resources/");
        return false;
    }

    if (!loadTypeChart(resPath + "type_chart.json")) {
        emit dataLoadFailed("无法加载属性克制表");
        return false;
    }

    if (!loadPokemonData(resPath + "pokemon_data.json")) {
        emit dataLoadFailed("无法加载宝可梦数据");
        return false;
    }

    if (!loadMoveData(resPath + "move_data.json")) {
        emit dataLoadFailed("无法加载技能数据");
        return false;
    }

    if (!loadItemData(resPath + "item_data.json")) {
        emit dataLoadFailed("无法加载道具数据");
        return false;
    }

    // 初始化玩家
    m_player.name = "训练家";
    m_player.team.clear();

    emit dataLoaded();
    return true;
}

bool GameEngine::loadTypeChart(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    return m_typeChart.loadFromJson(doc.object());
}

bool GameEngine::loadPokemonData(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    QJsonArray arr = doc.array();
    m_pokemonList.clear();
    for (const auto &v : arr)
        m_pokemonList.append(Pokemon::fromJson(v.toObject()));
    return !m_pokemonList.isEmpty();
}

bool GameEngine::loadMoveData(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    QJsonArray arr = doc.array();
    m_moveList.clear();
    for (const auto &v : arr)
        m_moveList.append(MoveData::fromJson(v.toObject()));
    return !m_moveList.isEmpty();
}

bool GameEngine::loadItemData(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return false;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    QJsonArray arr = doc.array();
    m_itemList.clear();
    for (const auto &v : arr)
        m_itemList.append(Item::fromJson(v.toObject()));
    return !m_itemList.isEmpty();
}

// ─────────────────────────────────────────────
// 数据查询
// ─────────────────────────────────────────────
const Pokemon *GameEngine::findPokemon(const QString &name) const
{
    for (const auto &p : m_pokemonList)
        if (p.name == name) return &p;
    return nullptr;
}

const MoveData *GameEngine::findMove(const QString &name) const
{
    for (const auto &m : m_moveList)
        if (m.name == name) return &m;
    return nullptr;
}

const Item *GameEngine::findItem(const QString &name) const
{
    for (const auto &item : m_itemList)
        if (item.name == name) return &item;
    return nullptr;
}

const Item &GameEngine::getItem(int index) const
{
    if (index >= 0 && index < m_itemList.size())
        return m_itemList[index];
    return m_itemList[0];  // 返回 None
}

// ─────────────────────────────────────────────
// 队伍管理
// ─────────────────────────────────────────────
bool GameEngine::addToTeam(const QString &pokemonName)
{
    if (m_player.team.size() >= 3) return false;

    // 检查是否已在队伍中
    for (const auto &p : m_player.team)
        if (p.name == pokemonName) return false;

    const Pokemon *base = findPokemon(pokemonName);
    if (!base) return false;

    m_player.team.append(*base);
    return true;
}

void GameEngine::removeFromTeam(int index)
{
    if (index >= 0 && index < m_player.team.size())
        m_player.team.removeAt(index);
}

// ─────────────────────────────────────────────
// 对战管理
// ─────────────────────────────────────────────
Battle *GameEngine::startBattle()
{
    if (m_player.team.size() != 3) return nullptr;

    // 生成 AI 队伍
    opponent = AITrainer();
    AITrainer *ai = &opponent;
    ai->difficulty = difficulty;
    ai->name = "对手训练家";

    QVector<int> usedIndices;
    auto *rng = QRandomGenerator::global();

    for (int i = 0; i < 3; ++i) {
        int idx;
        do {
            idx = rng->bounded(0, m_pokemonList.size());
        } while (usedIndices.contains(idx) && usedIndices.size() < m_pokemonList.size());
        usedIndices.append(idx);

        Pokemon p = m_pokemonList[idx];

        // 随机性格
        p.nature = NATURES[rng->bounded(0, NATURES.size())];

        // 标准努力值分配
        p.evs.reset();
        // 简单模板：根据最高种族值分配努力值
        int best = p.baseSpe;
        QString bestStat = "spe";
        if (p.baseAtk > best) { best = p.baseAtk; bestStat = "atk"; }
        if (p.baseSpA > best) { best = p.baseSpA; bestStat = "spa"; }
        if (bestStat == "spe") { p.evs.atk = 252; p.evs.spe = 252; p.evs.hp = 6; }
        else if (bestStat == "atk") { p.evs.atk = 252; p.evs.spe = 252; p.evs.hp = 6; }
        else { p.evs.spa = 252; p.evs.spe = 252; p.evs.hp = 6; }

        // 随机特性
        p.abilityIndex = rng->bounded(0, p.abilities.size());

        // 随机技能（从技能池中选4个）
        QVector<QString> pool = p.learnableMoves;
        for (int j = 0; j < 4 && !pool.isEmpty(); ++j) {
            int moveIdx = rng->bounded(0, pool.size());
            p.moves[j].moveName = pool[moveIdx];
            const MoveData *md = findMove(pool[moveIdx]);
            p.moves[j].currentPP = md ? md->maxPP : 10;
            pool.removeAt(moveIdx);
        }

        // 随机道具（20%概率带道具）
        if (rng->bounded(1, 101) <= 20) {
            p.heldItemIndex = rng->bounded(1, m_itemList.size()); // 排除 None
        }

        p.recalcStats();
        p.currentHP = p.maxHP;
        ai->team.append(p);
    }

    // 创建战斗
    if (m_battle) delete m_battle;
    m_battle = new Battle(this);
    m_battle->init(&m_player, ai, &m_typeChart);

    return m_battle;
}

// ─────────────────────────────────────────────
// 账号管理
// ─────────────────────────────────────────────
static QString resolvePath(const QString &filename)
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    return dir + "/" + filename;
}

QStringList GameEngine::listAccounts()
{
    QString path = resolvePath("accounts.json");
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    auto arr = QJsonDocument::fromJson(f.readAll()).array();
    f.close();
    QStringList list;
    for (const auto &v : arr) list.append(v.toString());
    return list;
}

bool GameEngine::createAccount(const QString &name)
{
    auto list = listAccounts();
    if (list.contains(name)) return false;
    list.append(name);
    QFile f(resolvePath("accounts.json"));
    if (!f.open(QIODevice::WriteOnly)) return false;
    QJsonArray arr;
    for (const auto &n : list) arr.append(n);
    f.write(QJsonDocument(arr).toJson());
    f.close();
    // 创建空预设文件
    QFile pf(presetPath(name));
    pf.open(QIODevice::WriteOnly);
    pf.write("{}");
    pf.close();
    return true;
}

void GameEngine::deleteAccount(const QString &name)
{
    auto list = listAccounts();
    list.removeAll(name);
    QFile f(resolvePath("accounts.json"));
    if (f.open(QIODevice::WriteOnly)) {
        QJsonArray arr;
        for (const auto &n : list) arr.append(n);
        f.write(QJsonDocument(arr).toJson());
        f.close();
    }
    QFile::remove(presetPath(name));
}

void GameEngine::login(const QString &name)
{
    m_accountName = name;
    m_player.name = name;
}

QString GameEngine::presetPath(const QString &account) const
{
    return resolvePath(QString("%1_presets.json").arg(QString::fromLatin1(account.toUtf8().toHex())));
}

// ─────────────────────────────────────────────
// 精灵预设（记住上次配置）
// ─────────────────────────────────────────────
void GameEngine::savePreset(const Pokemon &pkm)
{
    if (m_accountName.isEmpty()) return;
    QString path = presetPath(m_accountName);

    // 读取已有预设
    QJsonObject all;
    QFile rf(path);
    if (rf.open(QIODevice::ReadOnly)) {
        all = QJsonDocument::fromJson(rf.readAll()).object();
        rf.close();
    }

    // 更新当前精灵的预设
    QJsonObject preset;
    preset["nature"] = pkm.nature.index();
    preset["ev_hp"] = pkm.evs.hp;
    preset["ev_atk"] = pkm.evs.atk;
    preset["ev_def"] = pkm.evs.def;
    preset["ev_spa"] = pkm.evs.spa;
    preset["ev_spd"] = pkm.evs.spd;
    preset["ev_spe"] = pkm.evs.spe;
    preset["ability"] = pkm.abilityIndex;
    preset["item"] = pkm.heldItemIndex;
    preset["nickname"] = pkm.nickname;
    QJsonArray movesArr;
    for (int i = 0; i < 4; ++i)
        movesArr.append(pkm.moves[i].moveName);
    preset["moves"] = movesArr;

    all[pkm.name] = preset;

    QFile wf(path);
    if (wf.open(QIODevice::WriteOnly)) {
        wf.write(QJsonDocument(all).toJson());
        wf.close();
    }
}

bool GameEngine::loadPreset(const QString &name, int &natureIdx, EffortValues &evs,
                             int &abilityIdx, int &itemIdx, QStringList &moves,
                             QString &nickname)
{
    if (m_accountName.isEmpty()) return false;
    QString path = presetPath(m_accountName);

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;

    QJsonObject all = QJsonDocument::fromJson(f.readAll()).object();
    f.close();

    if (!all.contains(name)) return false;

    QJsonObject preset = all[name].toObject();
    natureIdx  = preset["nature"].toInt(0);
    evs.hp     = preset["ev_hp"].toInt();
    evs.atk    = preset["ev_atk"].toInt();
    evs.def    = preset["ev_def"].toInt();
    evs.spa    = preset["ev_spa"].toInt();
    evs.spd    = preset["ev_spd"].toInt();
    evs.spe    = preset["ev_spe"].toInt();
    abilityIdx = preset["ability"].toInt(0);
    itemIdx    = preset["item"].toInt(0);
    nickname   = preset["nickname"].toString("");
    moves.clear();
    QJsonArray arr = preset["moves"].toArray();
    for (const auto &m : arr)
        moves.append(m.toString());
    return true;
}

// ─────────────────────────────────────────────
// 存档 / 读档
// ─────────────────────────────────────────────
bool GameEngine::saveGame(const QString &filePath)
{
    if (!m_battle || m_battle->result()!=BattleResult::Ongoing ||
        m_battle->m_waitingForPlayerSwitch) return false;
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) return false;
    QByteArray payload;
    QDataStream ds(&payload,QIODevice::WriteOnly);
    ds.setVersion(QDataStream::Qt_6_0);

    // 写入魔术数字
    ds << QString("ARENA2");

    // 玩家队伍
    ds << (qint32)m_player.team.size();
    for (const auto &p : m_player.team) {
        ds << p.name << p.displayName;
        ds << (qint32)p.nature.index();
        ds << (qint32)p.evs.hp << (qint32)p.evs.atk << (qint32)p.evs.def
           << (qint32)p.evs.spa << (qint32)p.evs.spd << (qint32)p.evs.spe;
        ds << (qint32)p.abilityIndex;
        for (int i = 0; i < 4; ++i) {
            ds << p.moves[i].moveName << (qint32)p.moves[i].currentPP;
        }
        ds << (qint32)p.heldItemIndex;
        // 运行时状态
        ds << (qint32)p.currentHP << (qint32)p.status << (qint32)p.sleepTurns
           << (qint32)p.toxicCounter;
        ds << (qint32)p.stages.atk << (qint32)p.stages.def << (qint32)p.stages.spa
           << (qint32)p.stages.spd << (qint32)p.stages.spe;
        ds << p.confused << (qint32)p.confuseTurns;
        ds << p.choiceLocked << p.choiceMove;
        ds << p.focusSashUsed << p.protectUsed;
    }

    // AI 队伍（同样格式）
    if (m_battle && m_battle->ai()) {
        const auto &aiTeam = m_battle->ai()->team;
        ds << (qint32)aiTeam.size();
        for (const auto &p : aiTeam) {
            ds << p.name << p.displayName;
            ds << (qint32)p.nature.index();
            ds << (qint32)p.evs.hp << (qint32)p.evs.atk << (qint32)p.evs.def
               << (qint32)p.evs.spa << (qint32)p.evs.spd << (qint32)p.evs.spe;
            ds << (qint32)p.abilityIndex;
            for (int i = 0; i < 4; ++i) {
                ds << p.moves[i].moveName << (qint32)p.moves[i].currentPP;
            }
            ds << (qint32)p.heldItemIndex;
            ds << (qint32)p.currentHP << (qint32)p.status << (qint32)p.sleepTurns
               << (qint32)p.toxicCounter;
            ds << (qint32)p.stages.atk << (qint32)p.stages.def << (qint32)p.stages.spa
               << (qint32)p.stages.spd << (qint32)p.stages.spe;
            ds << p.confused << (qint32)p.confuseTurns;
            ds << p.choiceLocked << p.choiceMove;
            ds << p.focusSashUsed << p.protectUsed;
        }
    } else {
        ds << (qint32)0;
    }

    // 对战状态
    ds << (qint32)(m_battle ? m_battle->turnCount() : 0);

    ds << m_accountName << opponent.difficulty << int(m_battle->m_weather)
       << m_battle->m_weatherTurns << m_battle->m_log << m_battle->events;
    for (Trainer *t : {static_cast<Trainer*>(&m_player),static_cast<Trainer*>(&opponent)}) {
        ds << t->activeIndex << t->revealedIndices;
        for (auto &p : t->team)
            ds << p.nickname << p.protectStreak << p.charging << p.chargingMove
               << p.flinched << p.leechSeeded << p.itemRevealed << p.outrageTurns << p.outrageMove;
    }
    payload += QCryptographicHash::hash(payload,QCryptographicHash::Sha256);
    return ds.status()==QDataStream::Ok && file.write(payload)==payload.size() && file.commit();
}

bool GameEngine::resume(const QString &filePath)
{
    Player loadedPlayer;
    AITrainer loadedAI;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly) || file.size()>16777216) return false;
    QByteArray bytes=file.readAll();
    bool legacy=bytes.startsWith(QByteArray::fromHex("000000120050004b004d004e005f0053004100560045"));
    if (!legacy) {
        if (bytes.size()<32 || QCryptographicHash::hash(bytes.chopped(32),QCryptographicHash::Sha256)!=bytes.right(32)) return false;
        bytes.chop(32);
    }
    QDataStream ds(bytes);
    ds.setVersion(QDataStream::Qt_6_0);
    QString magic;
    ds >> magic;
    if (magic!=(legacy?"PKMN_SAVE":"ARENA2")) return false;

    // 读取玩家队伍
    auto readPokemon = [&ds, this](Pokemon &p) {
        qint32 natureIdx, hpEv, atkEv, defEv, spaEv, spdEv, speEv;
        qint32 abIdx, itemIdx, curHP, statusInt, sleepT, toxicC;
        qint32 atkSt, defSt, spaSt, spdSt, speSt, confTurns;

        ds >> p.name >> p.displayName;
        ds >> natureIdx;
        ds >> hpEv >> atkEv >> defEv >> spaEv >> spdEv >> speEv;
        ds >> abIdx;
        for (int i = 0; i < 4; ++i) {
            ds >> p.moves[i].moveName >> (qint32&)p.moves[i].currentPP;
        }
        ds >> itemIdx;
        ds >> curHP >> statusInt >> sleepT >> toxicC;
        ds >> atkSt >> defSt >> spaSt >> spdSt >> speSt;
        ds >> p.confused >> confTurns;
        ds >> p.choiceLocked >> p.choiceMove;
        ds >> p.focusSashUsed >> p.protectUsed;

        // 从基础数据恢复
        const Pokemon *base = findPokemon(p.name);
        if (!base || ds.status()!=QDataStream::Ok || statusInt<0 || statusInt>6 ||
            natureIdx<0 || natureIdx>=NATURES.size() || itemIdx<0 || itemIdx>=m_itemList.size() ||
            abIdx<0 || abIdx>=base->abilities.size()) return false;
        for (auto &slot : p.moves)
            if (slot.currentPP<0 || (!slot.moveName.isEmpty() && !findMove(slot.moveName))) return false;
        if (base) {
            p.type1 = base->type1; p.type2 = base->type2;
            p.baseHP = base->baseHP; p.baseAtk = base->baseAtk;
            p.baseDef = base->baseDef; p.baseSpA = base->baseSpA;
            p.baseSpD = base->baseSpD; p.baseSpe = base->baseSpe;
            p.learnableMoves = base->learnableMoves;
            p.abilities = base->abilities;
        }
        p.nature = (natureIdx >= 0 && natureIdx < NATURES.size()) ? NATURES[natureIdx] : NATURES[0];
        p.evs.hp = hpEv; p.evs.atk = atkEv; p.evs.def = defEv;
        p.evs.spa = spaEv; p.evs.spd = spdEv; p.evs.spe = speEv;
        p.abilityIndex = abIdx;
        p.heldItemIndex = itemIdx;
        p.recalcStats();
        p.currentHP = curHP;
        p.status = (StatusCondition)statusInt;
        p.sleepTurns = sleepT;
        p.toxicCounter = toxicC;
        p.stages.atk = atkSt; p.stages.def = defSt;
        p.stages.spa = spaSt; p.stages.spd = spdSt; p.stages.spe = speSt;
        p.confuseTurns = confTurns;
        return curHP>=0 && curHP<=p.maxHP;
    };

    qint32 teamSize;
    ds >> teamSize;
    if (teamSize!=3) return false;
    loadedPlayer.team.clear();
    for (int i = 0; i < teamSize; ++i) {
        Pokemon p;
        if (!readPokemon(p)) return false;
        loadedPlayer.team.append(p);
    }

    ds >> teamSize;
    if (teamSize!=3) return false;
    loadedAI.team.clear();
    for (int i = 0; i < teamSize; ++i) {
        Pokemon p;
        if (!readPokemon(p)) return false;
        loadedAI.team.append(p);
    }

    // Turn count
    qint32 tc;
    ds >> tc;
    QString owner=m_accountName;
    int weather=0, duration=0;
    QStringList log;
    QJsonArray events;
    if (!legacy) ds >> owner >> loadedAI.difficulty >> weather >> duration >> log >> events;
    for (Trainer *t : {static_cast<Trainer*>(&loadedPlayer),static_cast<Trainer*>(&loadedAI)}) {
        if (legacy) {
            while (t->activeIndex<3 && t->team[t->activeIndex].isFainted()) ++t->activeIndex;
            t->revealedIndices.insert(t->activeIndex);
        } else {
            ds >> t->activeIndex >> t->revealedIndices;
            for (auto &p : t->team)
                ds >> p.nickname >> p.protectStreak >> p.charging >> p.chargingMove
                   >> p.flinched >> p.leechSeeded >> p.itemRevealed >> p.outrageTurns >> p.outrageMove;
        }
        if (t->activeIndex<0 || t->activeIndex>=3 || t->active()->isFainted()) return false;
    }
    if (!ds.atEnd() || ds.status()!=QDataStream::Ok || owner!=m_accountName ||
        tc<0 || weather<0 || weather>4 || loadedAI.difficulty<0 || loadedAI.difficulty>2) return false;
    delete m_battle;
    m_player=loadedPlayer;
    m_player.name=owner;
    opponent=loadedAI;
    opponent.name="对手训练家";
    difficulty=opponent.difficulty;
    m_battle=new Battle(this);
    m_battle->m_player=&m_player;
    m_battle->m_ai=&opponent;
    m_battle->m_typeChart=&m_typeChart;
    m_battle->m_turnCount=tc;
    m_battle->m_weather=Weather(weather);
    m_battle->m_weatherTurns=duration;
    m_battle->m_log=log;
    m_battle->events=events;
    m_battle->addLog(QString("已恢复至第 %1 回合结束").arg(tc));
    return true;
}

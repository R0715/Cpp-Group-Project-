#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include <QObject>
#include <QVector>
#include <QJsonObject>
#include "pokemon.h"
#include "move.h"
#include "item.h"
#include "type_chart.h"
#include "trainer.h"
#include "battle.h"

/**
 * @brief 游戏引擎 —— 全局单例，管理整个应用生命周期
 *
 * 职责：
 * - 加载游戏数据（宝可梦/技能/属性表/道具）
 * - 维护玩家当前队伍
 * - 创建和管理对战
 * - 存档/读档（二进制文件 I/O）
 *
 * 存档格式（save.dat）：
 *   二进制 QDataStream 写入玩家 & AI 队伍完整状态
 *   包含：宝可梦配置 + 当前HP/PP/状态/能力等级
 */
class GameEngine : public QObject {
    Q_OBJECT

public:
    static GameEngine &instance();

    // ── 数据加载 ───────────────────────────────
    bool loadAllData();

    // ── 数据访问 ───────────────────────────────
    const QVector<Pokemon> &pokemonList() const { return m_pokemonList; }
    const QVector<MoveData> &moveList() const { return m_moveList; }
    const QVector<Item> &itemList() const { return m_itemList; }
    const TypeChart &typeChart() const { return m_typeChart; }
    const QVector<Nature> &natures() const { return NATURES; }

    /** 通过名称查找宝可梦数据 */
    const Pokemon *findPokemon(const QString &name) const;

    /** 通过名称查找招式数据 */
    const MoveData *findMove(const QString &name) const;

    /** 通过名称查找道具 */
    const Item *findItem(const QString &name) const;

    /** 通过索引查找道具 */
    const Item &getItem(int index) const;

    // ── 玩家队伍管理 ─────────────────────────────
    Player &player() { return m_player; }
    const Player &player() const { return m_player; }

    /** 添加宝可梦到玩家队伍 */
    bool addToTeam(const QString &pokemonName);

    /** 从玩家队伍移除 */
    void removeFromTeam(int index);

    /** 获取当前队伍 */
    const QVector<Pokemon> &playerTeam() const { return m_player.team; }

    // ── 对战管理 ────────────────────────────────
    Battle *currentBattle() { return m_battle; }

    /** 开始新对战 */
    int difficulty = 1;
    Battle *startBattle();
    bool resume(const QString &path);

    // ── 账号管理 ──────────────────────────────
    QStringList listAccounts();
    bool createAccount(const QString &name);
    void deleteAccount(const QString &name);
    void login(const QString &name);
    QString currentAccount() const { return m_accountName; }

    // ── 精灵预设（记住上次配置）─────────────────
    void savePreset(const Pokemon &pkm);
    bool loadPreset(const QString &name, int &natureIdx, EffortValues &evs,
                    int &abilityIdx, int &itemIdx, QStringList &moves,
                    QString &nickname);

    // ── 存档 / 读档 ─────────────────────────────
    /** 保存当前对战到文件 */
    bool saveGame(const QString &filePath);

    /** 从文件恢复对战 */


signals:
    void dataLoaded();
    void dataLoadFailed(const QString &error);

private:
    GameEngine() = default;
    ~GameEngine() = default;

    // ── 数据 ────────────────────────────────────
    QVector<Pokemon> m_pokemonList;
    QVector<MoveData> m_moveList;
    QVector<Item> m_itemList;
    TypeChart m_typeChart;

    // ── 玩家 ────────────────────────────────────
    Player m_player;
    QString m_accountName;

    // ── 对战 ────────────────────────────────────
    AITrainer opponent;
    Battle *m_battle = nullptr;

    // ── 内部方法 ───────────────────────────────
    bool loadPokemonData(const QString &path);
    bool loadMoveData(const QString &path);
    bool loadTypeChart(const QString &path);
    bool loadItemData(const QString &path);

    QString presetPath(const QString &account) const;
};

#endif // GAME_ENGINE_H

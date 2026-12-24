#include "review.h"
#include "backend/game_engine.h"
#include "frontend/mainwindow.h"
#include <QApplication>
#include <QDialog>
#include <QListWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QSqlDatabase>
#include <QStandardPaths>
#include <QFile>
#include <QUuid>
#include <QDebug>

#define CHECK(test) do { if (!(test)) { qCritical()<<"FAIL"<<__LINE__<<#test; return 1; } } while(false)

#include <QRandomGenerator>

// Controlled fixtures: only the decision RNG is seeded, never the live game.
static int checkStrategies(GameEngine &g)
{
    for (auto name:{"Blastoise","Charizard","Venusaur","Gengar"})
        CHECK(g.findPokemon(name));
    for (auto name:{"Tackle","Surf","AquaJet"})
        CHECK(g.findMove(name));
    for (int scenario=0; scenario<3; ++scenario) {
        AITrainer ai;
        ai.team={*g.findPokemon("Blastoise"),*g.findPokemon("Charizard")};
        Pokemon target=*g.findPokemon(scenario==1?"Venusaur":"Gengar");
        auto &p=ai.team[0];
        p.moves[0].moveName=scenario==2?"Surf":"Tackle";
        p.moves[0].currentPP=10;
        p.moves[1].moveName=scenario==2?"AquaJet":"Surf";
        p.moves[1].currentPP=scenario==1?0:10;
        if (scenario==1) p.currentHP=1;
        if (scenario==2) target.currentHP=1;
        for(int level=0;level<3;++level) {
            ai.difficulty=level;
            QRandomGenerator random(42);
            auto action=ai.chooseAction(target,random);
            qInfo().noquote()<<"AI"<<scenario<<level<<action<<ai.reason;
            CHECK(!ai.reason.isEmpty());
            CHECK(action=="move_0" || (action=="move_1" && scenario!=1) ||
                  (action=="switch_1" && scenario==1 && level!=0));
            if (scenario==0 && level>0) CHECK(action=="move_1");
            if (scenario==1 && level==2) CHECK(action=="switch_1");
            if (scenario==2 && level>0) CHECK(action==(level==2?"move_1":"move_0"));
        }
    }
    return 0;
}

int runChecks()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName("ArenaTest-"+QUuid::createUuid().toString(QUuid::Id128));
    QTemporaryDir temp;
    CHECK(temp.isValid());
    auto &g=GameEngine::instance();
    CHECK(g.pokemonList().size()>=3);
    CHECK(checkStrategies(g)==0);
    MainWindow window;
    g.login("test-A");
    g.player().team=g.pokemonList().mid(0,3);
    for (auto &p:g.player().team) {
        p.moves[0].moveName="Tackle";
        CHECK(g.findMove(p.moves[0].moveName));
        p.moves[0].currentPP=10;
    }
    auto b=g.startBattle();
    CHECK(b);
    b->ai()->team=g.player().team;
    for(int level=0;level<3;level++) {
        b->ai()->difficulty=level;
        CHECK(b->ai()->decideAction(*g.player().active())=="move_0");
        CHECK(!b->ai()->reason.isEmpty());
    }
    b->executeRound(0);
    CHECK(b->turnCount()==1 && b->events.size()>=2);
    b->executeRound(-1,1);
    CHECK(b->turnCount()==2 && g.player().activeIndex==1);
    CHECK(g.player().revealedIndices.contains(1));
    b->ai()->activeIndex=2;
    b->setWeather(Weather::Rain);
    auto p=g.player().active();
    p->currentHP=17;
    p->status=StatusCondition::Burn;
    p->leechSeeded=true;
    p->stages.spa=2;
    auto file=temp.filePath("round.dat");
    CHECK(g.saveGame(file));
    auto snapshot=b->report();
    g.login("test-B");
    CHECK(!g.resume(file));
    CHECK(g.currentBattle()==b && b->report()==snapshot);
    g.login("test-A");
    const auto events=b->events;
    for(int pass=0;pass<2;++pass) {
        g.player().active()->currentHP=1;
        CHECK(g.resume(file));
        b=g.currentBattle();
        CHECK(b->weather()==Weather::Rain && b->turnCount()==2 && b->events==events);
        CHECK(g.player().activeIndex==1 && b->ai()->activeIndex==2 && b->ai()->difficulty==2);
        CHECK(g.player().revealedIndices.contains(1));
        const auto &active=*g.player().active();
        CHECK(active.currentHP==17 && active.leechSeeded && active.stages.spa==2);
        CHECK(active.status==StatusCondition::Burn);
        CHECK(g.saveGame(file));
    }
    snapshot=b->report();
    QFile broken(file);
    CHECK(broken.open(QIODevice::ReadWrite));
    auto bytes=broken.readAll();
    CHECK(bytes.size()>100);
    bytes[50]=char(bytes.at(50)^1);
    CHECK(broken.seek(0) && broken.write(bytes)==bytes.size());
    broken.close();
    CHECK(!g.resume(file) && g.currentBattle()==b && b->report()==snapshot);
    CHECK(broken.resize(50));
    CHECK(!g.resume(file) && g.currentBattle()==b && b->report()==snapshot);
    CHECK(g.player().active()->currentHP==17);
    qInfo()<<"SAVE PASS: switch, two round trips, wrong owner, bit flip, truncation";
    g.currentBattle()->forfeit();
    auto report=g.currentBattle()->report();
    CHECK(archiveMatch(report));
    auto count=[&](QString account) {
        g.login(account);
        int size=-1;
        QTimer::singleShot(0,[&]{
            auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!dialog) return;
            if(auto list=dialog->findChild<QListWidget*>()) size=list->count();
            dialog->reject();
        });
        showHistory(&window);
        return size;
    };
    CHECK(count("test-B")==0 && count("test-A")==1);
    QTimer::singleShot(0,[]{if(auto d=QApplication::activeModalWidget()) d->close();});
    showReview(&window,report,true);
    g.difficulty=0;
    b=g.startBattle();
    b->ai()->team=QVector<Pokemon>(3,g.pokemonList().first());
    g.player().active()->moves[0].moveName="AuraSphere";
    g.player().active()->moves[0].currentPP=10;
    g.player().active()->stages.spe=6;
    for (auto &enemy:b->ai()->team) {
        enemy.currentHP=1;
        enemy.moves[0].moveName="Tackle";
        enemy.moves[0].currentPP=10;
    }
    int endings=0;
    QObject::connect(b,&Battle::battleEnded,b,[&](BattleResult){++endings;});
    for(int i=0;i<3;i++) b->executeRound(0);
    CHECK(b->result()==BattleResult::PlayerWin && b->turnCount()==3 && endings==1);
    int damage=0,kos=0;
    for (auto event:b->events) {
        damage+=event.toObject()["damage"].toInt();
        kos+=event.toObject()["ko"].toBool();
    }
    CHECK(damage==3 && kos==3 && archiveMatch(b->report()) && count("test-A")==2);
    QObject::disconnect(b,nullptr,b,nullptr);
    CHECK(eraseHistory("test-A") && count("test-A")==0);
    auto db=QSqlDatabase::database();
    auto path=db.databaseName();
    db.close();
    QFile::remove(path);
    qInfo()<<"PASS: data, window, AI levels, turn, save/resume twice, corruption, accounts, SQLite, review, three KOs, single win signal, history deletion";
    return 0;
}

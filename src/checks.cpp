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

int runChecks()
{
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName("ArenaTest-"+QUuid::createUuid().toString(QUuid::Id128));
    QTemporaryDir temp;
    CHECK(temp.isValid());
    auto &g=GameEngine::instance();
    CHECK(g.pokemonList().size()>=3);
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
    g.player().activeIndex=1;
    b->ai()->activeIndex=2;
    b->setWeather(Weather::Rain);
    auto p=g.player().active();
    p->currentHP=17;
    p->leechSeeded=true;
    p->stages.spa=2;
    auto file=temp.filePath("round.dat");
    CHECK(g.saveGame(file));
    g.login("test-B");
    CHECK(!g.resume(file));
    g.login("test-A");
    CHECK(g.resume(file));
    b=g.currentBattle();
    CHECK(b->weather()==Weather::Rain && b->turnCount()==1 && b->events.size()>=2);
    CHECK(g.player().activeIndex==1 && b->ai()->activeIndex==2 && b->ai()->difficulty==2);
    CHECK(g.player().active()->currentHP==17 && g.player().active()->leechSeeded);
    CHECK(g.player().active()->stages.spa==2);
    CHECK(g.saveGame(file) && g.resume(file));
    QFile broken(file);
    CHECK(broken.resize(50));
    CHECK(!g.resume(file) && g.currentBattle()->turnCount()==1);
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

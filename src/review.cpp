#include "review.h"
#include "backend/game_engine.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>
#include <QDialog>
#include <QLabel>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QTabWidget>

static QStringList levels={"入门","标准","挑战"};
static QStringList results={"全部结果","胜利","失败","投降"};

static bool openStore()
{
    if (QSqlDatabase::contains() && QSqlDatabase::database().isOpen()) return true;
    auto db=QSqlDatabase::contains()?QSqlDatabase::database():QSqlDatabase::addDatabase("QSQLITE");
    QString dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QDir().mkpath(dir);
    db.setDatabaseName(dir+"/arena.sqlite");
    return db.open() && QSqlQuery().exec("CREATE TABLE IF NOT EXISTS matches("
       "id INTEGER PRIMARY KEY,owner TEXT,played TEXT,level INTEGER,result INTEGER,turns INTEGER,data BLOB)");
}

static QString owner() { return GameEngine::instance().currentAccount(); }

bool eraseHistory(const QString &account)
{
    if (!openStore()) return false;
    QSqlQuery q;
    q.prepare("DELETE FROM matches WHERE owner=?");
    q.addBindValue(account);
    return q.exec();
}

bool archiveMatch(const QByteArray &data)
{
    if (!openStore()) return false;
    auto r=QJsonDocument::fromJson(data).object();
    QSqlQuery q;
    q.prepare("INSERT INTO matches(owner,played,level,result,turns,data) VALUES(?,datetime('now','localtime'),?,?,?,?)");
    q.addBindValue(owner());
    for (auto key:{"level","result","turns"}) q.addBindValue(r[key].toInt());
    q.addBindValue(data);
    return q.exec();
}

static void style(QDialog &d)
{
    d.resize(780,565);
    d.setStyleSheet(R"(
        QDialog {background:#101d30}
        QLabel {color:#deebfc;font-size:15px}
        QPushButton,QComboBox {background:#205488;color:white;padding:9px 16px;border-radius:6px}
        QPushButton:hover {background:#157d80}
        QListWidget,QPlainTextEdit {background:#162a43;color:#ebf4fe;border:0;padding:10px;font-size:15px}
        QListWidget::item {padding:12px}
        QListWidget::item:selected {background:#226970}
        QProgressBar {background:#29405a;color:white;text-align:center;border:0;height:22px}
        QProgressBar::chunk {background:#087e83}
        QTabWidget::pane {border:0}
        QTabBar::tab {padding:9px 24px;background:#243951;color:white}
        QTabBar::tab:selected {background:#087e83}
    )");
}

void showHistory(QWidget *parent)
{
    if (!openStore()) { QMessageBox::warning(parent,"战绩","无法打开本地数据库"); return; }
    QDialog d(parent);
    style(d);
    d.setWindowTitle("战绩中心");
    auto layout=new QVBoxLayout(&d);
    auto row=new QHBoxLayout;
    auto level=new QComboBox;
    level->addItem("全部难度");
    level->addItems(levels);
    auto result=new QComboBox;
    result->addItems(results);
    row->addWidget(level);
    row->addWidget(result);
    auto summary=new QLabel;
    row->addWidget(summary,1);
    layout->addLayout(row);
    auto list=new QListWidget;
    layout->addWidget(list);
    auto reload=[&] {
        list->clear();
        QSqlQuery q;
        q.prepare("SELECT id,played,level,result,turns FROM matches WHERE owner=? ORDER BY id DESC");
        q.addBindValue(owner());
        int wins=0;
        if (!q.exec()) { summary->setText("查询失败"); return; }
        while(q.next()) {
            int l=q.value(2).toInt(),r=q.value(3).toInt();
            if ((level->currentIndex() && level->currentIndex()!=l+1) ||
                (result->currentIndex() && result->currentIndex()!=r)) continue;
            wins+=r==1;
            auto item=new QListWidgetItem(QString("%1     /     %2     /     %3     /     %4 回合")
                .arg(q.value(1).toString(),levels.value(l),results.value(r),q.value(4).toString()),list);
            item->setData(Qt::UserRole,q.value(0));
        }
        list->setCurrentRow(0);
        summary->setText(QString("  当前筛选   %1 场   %2 胜   胜率 %3%").arg(list->count()).arg(wins)
                         .arg(list->count()?100.0*wins/list->count():0,0,'f',1));
    };
    for (auto box:{level,result}) QObject::connect(box,&QComboBox::currentIndexChanged,&d,reload);
    auto buttons=new QHBoxLayout;
    auto view=new QPushButton("查看统计与回放");
    auto remove=new QPushButton("删除选中记录");
    buttons->addWidget(view);
    buttons->addWidget(remove);
    layout->addLayout(buttons);
    auto action=[&](bool erase) {
        if (!list->currentItem()) return;
        if (erase && QMessageBox::question(&d,"确认删除","永久删除这场战绩？")!=QMessageBox::Yes) return;
        QSqlQuery q;
        q.prepare(erase?"DELETE FROM matches WHERE owner=? AND id=?":"SELECT data FROM matches WHERE owner=? AND id=?");
        q.addBindValue(owner());
        q.addBindValue(list->currentItem()->data(Qt::UserRole));
        if (!q.exec()) { QMessageBox::warning(&d,"战绩","操作失败"); return; }
        if (erase) reload();
        else if(q.next()) showReview(&d,q.value(0).toByteArray(),false);
    };
    QObject::connect(view,&QPushButton::clicked,&d,[&]{action(false);});
    QObject::connect(list,&QListWidget::itemDoubleClicked,&d,[&]{action(false);});
    QObject::connect(remove,&QPushButton::clicked,&d,[&]{action(true);});
    reload();
    d.exec();
}

bool showReview(QWidget *parent,const QByteArray &data,bool recent)
{
    auto r=QJsonDocument::fromJson(data).object();
    QDialog d(parent);
    style(d);
    d.setWindowTitle("战斗分析");
    auto layout=new QVBoxLayout(&d);
    auto title=new QLabel(QString("%1   /   %2模式   /   %3 回合").arg(results.value(r["result"].toInt()),
                         levels.value(r["level"].toInt())).arg(r["turns"].toInt()));
    title->setStyleSheet("font-size:25px;font-weight:bold;padding:12px;color:#65dfc9");
    layout->addWidget(title);
    struct Stats { int damage=0,ko=0,crit=0,uses=0,miss=0,swaps=0; } stats[2];
    QMap<int,QStringList> turns;
    int damage[3]={};
    QString names[3];
    for (auto v:r["events"].toArray()) {
        auto e=v.toObject();
        auto &lines=turns[e["turn"].toInt()];
        if(e["kind"]=="plan") {lines<<"AI 计划   "+e["text"].toString();continue;}
        int side=e["player"].toBool()?0:1;
        auto &s=stats[side];
        QString prefix=side?"对方   ":"我方   ";
        QString name=e["actor"].toString();
        if(e["kind"]=="switch") {s.swaps++;lines<<prefix+"换入 "+name;continue;}
        int n=e["damage"].toInt(),slot=e["slot"].toInt();
        s.damage+=n;
        s.ko+=e["ko"].toBool();
        s.crit+=e["crit"].toBool();
        s.uses++;
        s.miss+=e["miss"].toBool();
        if(!side && slot>=0 && slot<3){damage[slot]+=n;names[slot]=name;}
        lines<<prefix+name+" · "+e["move"].toString()+" → "+e["target"].toString()+
               QString("    伤害 %1    剩余 HP %2").arg(n).arg(e["hp"].toInt())+
               (e["miss"].toBool()?"   未命中":e["crit"].toBool()?"   会心":"");
    }
    auto tabs=new QTabWidget;
    layout->addWidget(tabs);
    auto panel=new QWidget;
    auto box=new QVBoxLayout(panel);
    for(int i=0;i<2;++i){
        auto s=stats[i];
        box->addWidget(new QLabel(QString("%1    招式伤害 %2    承伤 %3    击倒 %4    会心 %5    换人 %6    命中 %7")
            .arg(i?"对方":"我方").arg(s.damage).arg(stats[1-i].damage).arg(s.ko).arg(s.crit).arg(s.swaps)
            .arg(s.uses?QString::number(100*(s.uses-s.miss)/s.uses)+"%":"—")));
        auto bar=new QProgressBar;
        bar->setRange(0,qMax(1,qMax(stats[0].damage,stats[1].damage)));
        bar->setValue(s.damage);
        bar->setFormat("%v HP");
        box->addWidget(bar);
    }
    int best=int(std::max_element(damage,damage+3)-damage);
    auto mvp=new QLabel(damage[best]?QString("我方输出 MVP    %1    ·    %2 HP").arg(names[best]).arg(damage[best]):"暂无输出 MVP");
    mvp->setTextFormat(Qt::PlainText);
    box->addWidget(mvp);
    box->addWidget(new QLabel("只统计招式直接伤害和击倒。换人含强制登场，命中按已执行招式中未报失手的比例计算。"));
    tabs->addTab(panel,"双方统计");
    auto replay=new QWidget;
    auto row=new QHBoxLayout(replay);
    auto steps=new QListWidget;
    steps->setMaximumWidth(145);
    auto detail=new QPlainTextEdit;
    detail->setReadOnly(true);
    row->addWidget(steps);
    row->addWidget(detail);
    for(int t:turns.keys()) steps->addItem(QString("第 %1 回合").arg(t));
    QObject::connect(steps,&QListWidget::currentRowChanged,&d,[&](int i){
        if(i>=0) detail->setPlainText(turns.value(turns.keys().value(i)).join("\n\n"));
    });
    steps->setCurrentRow(0);
    if(turns.isEmpty()) detail->setPlainText("没有已记录的回合。");
    tabs->addTab(replay,"逐回合复盘");
    QStringList log;
    for(auto v:r["log"].toArray()) log<<v.toString();
    auto transcript=new QPlainTextEdit(log.join("\n"));
    transcript->setReadOnly(true);
    tabs->addTab(transcript,"完整日志");
    auto actions=new QHBoxLayout;
    layout->addLayout(actions);
    if(recent){
        auto again=new QPushButton("再战一局 · 重新配队");
        actions->addWidget(again);
        QObject::connect(again,&QPushButton::clicked,&d,&QDialog::accept);
    }
    auto close=new QPushButton(recent?"返回菜单":"返回战绩");
    actions->addWidget(close);
    QObject::connect(close,&QPushButton::clicked,&d,&QDialog::reject);
    return d.exec()==QDialog::Accepted;
}

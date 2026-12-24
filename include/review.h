#pragma once
#include <QByteArray>
class QWidget;
class QString;
bool eraseHistory(const QString &owner);
bool archiveMatch(const QByteArray &data);
void showHistory(QWidget *parent);
bool showReview(QWidget *parent,const QByteArray &data,bool recent);
int runChecks();

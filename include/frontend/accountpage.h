#ifndef ACCOUNTPAGE_H
#define ACCOUNTPAGE_H

#include <QWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

class AccountPage : public QWidget {
    Q_OBJECT

public:
    explicit AccountPage(QWidget *parent = nullptr);

    void refreshAccountList();

signals:
    void accountSelected(const QString &name);

private slots:
    void onCreate();
    void onDelete();
    void onLogin();

private:
    QListWidget *m_accountList;
    QLineEdit *m_nameEdit;
    QPushButton *m_btnCreate;
    QPushButton *m_btnDelete;
    QPushButton *m_btnLogin;
    QLabel *m_statusLabel;
};

#endif

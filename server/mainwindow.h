#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpServer>
#include <QSemaphore>
#include <QList>
#include <QMap>
#include <QJsonObject>
#include <QThreadPool>
#include "clientthread.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr) : QTcpServer(parent) {}

protected:
    void incomingConnection(qintptr handle) override
    {
        emit newDescriptor(handle);
    }

signals:
    void newDescriptor(qintptr handle);
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnServer_clicked();
    void onNewDescriptor(qintptr handle);
    void onJsonReceived(ClientThread *worker, const QJsonObject &obj);
    void onClientDisconnected(ClientThread *worker);
    void appendLog(const QString &text);

private:
    void broadcast(const QJsonObject &obj);
    void sendUserList();
    void stopServer();

    Ui::MainWindow *ui = nullptr;
    ChatServer *m_server = nullptr;
    QThreadPool *m_broadcastPool = nullptr;

    QList<ClientThread*> m_clients;
    QMap<QString, ClientThread*> m_users;
    QSemaphore m_semaphore{20};
    bool m_stopping = false;
};

#endif
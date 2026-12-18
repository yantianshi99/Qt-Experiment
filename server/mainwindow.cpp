#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "broadcasttask.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QPointer>
#include <QHostAddress>
#include <QTextDocument>
#include <QTcpSocket>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->logEdit->setReadOnly(true);
    ui->logEdit->document()->setMaximumBlockCount(2000);
    ui->btnServer->setText("启动服务器");

    m_broadcastPool = new QThreadPool(this);
    m_broadcastPool->setMaxThreadCount(1);

    m_server = new ChatServer(this);
    connect(m_server, &ChatServer::newDescriptor,
            this, &MainWindow::onNewDescriptor);
}

MainWindow::~MainWindow()
{
    stopServer();
    delete ui;
}

void MainWindow::appendLog(const QString &text)
{
    ui->logEdit->append(text);
}

void MainWindow::on_btnServer_clicked()
{
    if (!m_server->isListening()) {
        if (!m_server->listen(QHostAddress::Any, 8888)) {
            appendLog("服务器启动失败: " + m_server->errorString());
            return;
        }
        ui->btnServer->setText("停止服务器");
        appendLog("服务器已启动，监听端口 8888");
    } else {
        stopServer();
    }
}

void MainWindow::stopServer()
{
    if (!m_server || !m_server->isListening())
        return;

    m_stopping = true;
    m_server->close();

    int count = m_clients.size();

    for (ClientThread *t : m_clients) {
        t->disconnect(this);
        t->stop();
    }

    for (ClientThread *t : m_clients) {
        t->wait(1000);
        t->deleteLater();
    }

    m_clients.clear();
    m_users.clear();

    for (int i = 0; i < count; ++i)
        m_semaphore.release();

    m_stopping = false;

    ui->btnServer->setText("启动服务器");
    appendLog("服务器已停止");
}

void MainWindow::onNewDescriptor(qintptr handle)
{
    if (!m_semaphore.tryAcquire()) {
        QTcpSocket tmp;
        if (tmp.setSocketDescriptor(handle)) {
            tmp.write("{\"type\":\"error\",\"text\":\"服务器连接已满\"}\n");
            tmp.flush();
            tmp.disconnectFromHost();
        }
        return;
    }

    ClientThread *t = new ClientThread(handle, this);
    m_clients.append(t);

    connect(t, &ClientThread::jsonReceived,
            this, &MainWindow::onJsonReceived);
    connect(t, &ClientThread::disconnected,
            this, &MainWindow::onClientDisconnected);
    connect(t, &ClientThread::logMessage,
            this, &MainWindow::appendLog);

    t->start();
}

void MainWindow::broadcast(const QJsonObject &obj)
{
    appendLog("broadcast received");

    QString compact = QString::fromUtf8(
        QJsonDocument(obj).toJson(QJsonDocument::Compact));

    QList<QPointer<ClientThread>> targets;

    for (ClientThread *c : m_users.values()) {
        appendLog(QString("Sending to %1 - %2")
                      .arg(c->userName(), compact));
        targets.append(c);
    }

    m_broadcastPool->start(new BroadcastTask(targets, obj));
}

void MainWindow::sendUserList()
{
    QStringList names = m_users.keys();

    QJsonObject obj;
    obj["type"] = "userlist";
    obj["userlist"] = QJsonArray::fromStringList(names);

    broadcast(obj);
}

void MainWindow::onJsonReceived(ClientThread *worker, const QJsonObject &obj)
{
    appendLog("JSON received " + QString::fromUtf8(
                  QJsonDocument(obj).toJson(QJsonDocument::Indented)));

    QString type = obj.value("type").toString();

    if (type == "login") {
        if (!worker->userName().isEmpty())
            return;

        QString name = obj.value("username").toString().trimmed();

        if (name.isEmpty() || m_users.contains(name)) {
            worker->queueMessage(
                QJsonObject{{"type", "error"}, {"text", "昵称无效或已存在"}});
            return;
        }

        worker->setUserName(name);
        m_users.insert(name, worker);

        broadcast(QJsonObject{{"type", "newuser"}, {"username", name}});
        sendUserList();
    }
    else if (type == "message") {
        if (worker->userName().isEmpty()) {
            worker->queueMessage(
                QJsonObject{{"type", "error"}, {"text", "请先登录"}});
            return;
        }

        QJsonObject out = obj;
        out["type"] = "message";
        out["sender"] = worker->userName();

        broadcast(out);
    }
    else if (type == "private") {
        if (worker->userName().isEmpty()) {
            worker->queueMessage(
                QJsonObject{{"type", "error"}, {"text", "请先登录"}});
            return;
        }

        QString target = obj.value("target").toString();

        QJsonObject out = obj;
        out["type"] = "private";
        out["sender"] = worker->userName();

        if (m_users.contains(target)) {
            m_users.value(target)->queueMessage(out);

            if (target != worker->userName())
                worker->queueMessage(out);
        } else {
            worker->queueMessage(
                QJsonObject{{"type", "error"}, {"text", "目标用户不在线"}});
        }
    }
}

void MainWindow::onClientDisconnected(ClientThread *worker)
{
    if (m_stopping)
        return;

    if (!m_clients.contains(worker))
        return;

    QString name = worker->userName();

    m_clients.removeOne(worker);
    if (!name.isEmpty())
        m_users.remove(name);

    worker->stop();
    worker->wait(1000);
    worker->deleteLater();

    m_semaphore.release();

    if (!name.isEmpty()) {
        appendLog("用户断开连接: " + name);
        broadcast(QJsonObject{{"type", "userleft"}, {"username", name}});
        sendUserList();
    } else {
        appendLog("未登录连接断开");
    }
}
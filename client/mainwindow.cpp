#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonArray>
#include <QMessageBox>
#include <QCloseEvent>
#include <QTextDocument>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->ipEdit->setText("127.0.0.1");
    ui->msgBrowser->document()->setMaximumBlockCount(2000);

    setChatEnabled(false);

    m_socket = new QTcpSocket(this);

    connect(m_socket, &QTcpSocket::connected,
            this, &MainWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &MainWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &MainWindow::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred,
            this, &MainWindow::onErrorOccurred);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->disconnectFromHost();

    QMainWindow::closeEvent(event);
}

void MainWindow::setChatEnabled(bool enabled)
{
    ui->msgBrowser->setEnabled(enabled);
    ui->userList->setEnabled(enabled);
    ui->msgEdit->setEnabled(enabled);
    ui->btnSend->setEnabled(enabled);
    ui->btnExit->setEnabled(enabled);
}

void MainWindow::appendMessage(const QString &text)
{
    ui->msgBrowser->append(text);
}

void MainWindow::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');

    m_socket->write(data);
    m_socket->flush();
}

void MainWindow::on_btnLogin_clicked()
{
    QString ip = ui->ipEdit->text().trimmed();
    m_username = ui->nameEdit->text().trimmed();

    if (ip.isEmpty() || m_username.isEmpty()) {
        QMessageBox::warning(this, "提示", "IP和昵称不能为空");
        return;
    }

    ui->btnLogin->setEnabled(false);

    m_socket->abort();
    m_loginPending = true;
    m_loggedIn = false;
    setChatEnabled(false);

    m_socket->connectToHost(ip, 8888);
}

void MainWindow::onConnected()
{
    sendJson(QJsonObject{{"type", "login"}, {"username", m_username}});
    appendMessage("系统: 已连接服务器，等待登录确认...");
}

void MainWindow::onDisconnected()
{
    m_loginPending = false;
    m_loggedIn = false;

    setChatEnabled(false);

    ui->btnLogin->setEnabled(true);
    ui->ipEdit->setEnabled(true);
    ui->nameEdit->setEnabled(true);

    appendMessage("系统: 与服务器断开连接");
}

void MainWindow::onErrorOccurred(QAbstractSocket::SocketError)
{
    appendMessage("连接错误: " + m_socket->errorString());

    m_loginPending = false;
    ui->btnLogin->setEnabled(true);
}

void MainWindow::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    while (true) {
        int idx = m_buffer.indexOf('\n');
        if (idx < 0)
            break;

        QByteArray line = m_buffer.left(idx).trimmed();
        m_buffer.remove(0, idx + 1);

        if (line.isEmpty())
            continue;

        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(line, &err);

        if (err.error != QJsonParseError::NoError || !doc.isObject())
            continue;

        QJsonObject obj = doc.object();
        QString type = obj.value("type").toString();

        if (type == "message") {
            appendMessage(QString("%1 : %2")
                              .arg(obj.value("sender").toString(),
                                   obj.value("text").toString()));
        }
        else if (type == "private") {
            appendMessage(QString("[私聊] %1 : %2")
                              .arg(obj.value("sender").toString(),
                                   obj.value("text").toString()));
        }
        else if (type == "newuser") {
            appendMessage("系统: " + obj.value("username").toString() + " 加入");
        }
        else if (type == "userleft") {
            appendMessage("系统: " + obj.value("username").toString() + " 离开");
        }
        else if (type == "userlist") {
            QStringList list;
            for (const QJsonValue &v : obj.value("userlist").toArray())
                list << v.toString();

            updateUserList(list);

            if (m_loginPending) {
                m_loginPending = false;
                m_loggedIn = true;

                setChatEnabled(true);
                ui->ipEdit->setEnabled(false);
                ui->nameEdit->setEnabled(false);
                ui->btnLogin->setEnabled(false);

                appendMessage("系统: 登录成功");
            }
        }
        else if (type == "error") {
            QString text = obj.value("text").toString();
            appendMessage("错误: " + text);
            QMessageBox::warning(this, "提示", text);

            if (m_loginPending) {
                m_loginPending = false;
                m_loggedIn = false;

                setChatEnabled(false);
                ui->btnLogin->setEnabled(true);
                ui->ipEdit->setEnabled(true);
                ui->nameEdit->setEnabled(true);

                if (m_socket->state() == QAbstractSocket::ConnectedState)
                    m_socket->disconnectFromHost();
            }
        }
    }
}

void MainWindow::updateUserList(const QStringList &list)
{
    ui->userList->clear();

    for (const QString &u : list)
        ui->userList->addItem(u == m_username ? u + "*" : u);
}

void MainWindow::on_btnSend_clicked()
{
    QString text = ui->msgEdit->text().trimmed();

    if (text.isEmpty() || !m_loggedIn)
        return;

    if (text.startsWith('@')) {
        int sp = text.indexOf(' ');

        if (sp > 1) {
            QString target = text.mid(1, sp - 1);
            QString content = text.mid(sp + 1).trimmed();

            sendJson(QJsonObject{
                {"type", "private"},
                {"sender", m_username},
                {"target", target},
                {"text", content}
            });

            ui->msgEdit->clear();
            return;
        }
    }

    sendJson(QJsonObject{
        {"type", "message"},
        {"sender", m_username},
        {"text", text}
    });

    ui->msgEdit->clear();
}

void MainWindow::on_btnExit_clicked()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->disconnectFromHost();

    m_loginPending = false;
    m_loggedIn = false;

    setChatEnabled(false);

    ui->btnLogin->setEnabled(true);
    ui->ipEdit->setEnabled(true);
    ui->nameEdit->setEnabled(true);
}
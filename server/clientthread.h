#ifndef CLIENTTHREAD_H
#define CLIENTTHREAD_H

#include <QThread>
#include <QTcpSocket>
#include <QJsonObject>
#include <QQueue>
#include <QMutex>
#include <atomic>

class ClientThread : public QThread
{
    Q_OBJECT
public:
    explicit ClientThread(qintptr descriptor, QObject *parent = nullptr);

    void setUserName(const QString &name) { m_userName = name; }
    QString userName() const { return m_userName; }

    void queueMessage(const QJsonObject &obj);
    void stop() { m_running = false; }

signals:
    void jsonReceived(ClientThread *self, const QJsonObject &obj);
    void disconnected(ClientThread *self);
    void logMessage(const QString &msg);

protected:
    void run() override;

private:
    qintptr m_descriptor;
    QString m_userName;
    QQueue<QByteArray> m_sendQueue;
    QMutex m_mutex;
    std::atomic<bool> m_running{true};
};

#endif
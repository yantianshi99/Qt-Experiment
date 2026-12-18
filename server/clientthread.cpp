#include "clientthread.h"
#include <QJsonDocument>
#include <QJsonParseError>

ClientThread::ClientThread(qintptr descriptor, QObject *parent)
    : QThread(parent), m_descriptor(descriptor)
{
}

void ClientThread::queueMessage(const QJsonObject &obj)
{
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');

    QMutexLocker locker(&m_mutex);
    if (m_running)
        m_sendQueue.enqueue(data);
}

void ClientThread::run()
{
    QTcpSocket socket;

    if (!socket.setSocketDescriptor(m_descriptor)) {
        emit logMessage("Socket设置失败");
        emit disconnected(this);
        return;
    }

    emit logMessage("新的用户连接上了");

    QByteArray buffer;

    while (m_running && socket.state() == QAbstractSocket::ConnectedState) {
        if (socket.waitForReadyRead(50)) {
            buffer.append(socket.readAll());

            while (true) {
                int idx = buffer.indexOf('\n');
                if (idx < 0)
                    break;

                QByteArray line = buffer.left(idx).trimmed();
                buffer.remove(0, idx + 1);

                if (line.isEmpty())
                    continue;

                QJsonParseError err;
                QJsonDocument doc = QJsonDocument::fromJson(line, &err);

                if (err.error == QJsonParseError::NoError && doc.isObject()) {
                    emit jsonReceived(this, doc.object());
                }
            }
        }

        QList<QByteArray> toSend;
        {
            QMutexLocker locker(&m_mutex);
            while (!m_sendQueue.isEmpty())
                toSend.append(m_sendQueue.dequeue());
        }

        for (const QByteArray &data : toSend) {
            if (socket.state() == QAbstractSocket::ConnectedState) {
                socket.write(data);
                socket.flush();
            }
        }

        if (socket.state() != QAbstractSocket::ConnectedState)
            break;
    }

    socket.disconnectFromHost();
    emit disconnected(this);
}
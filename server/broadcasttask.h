#ifndef BROADCASTTASK_H
#define BROADCASTTASK_H

#include <QRunnable>
#include <QPointer>
#include <QList>
#include <QJsonObject>
#include "clientthread.h"

class BroadcastTask : public QRunnable
{
public:
    BroadcastTask(const QList<QPointer<ClientThread>> &targets,
                  const QJsonObject &obj)
        : m_targets(targets), m_obj(obj)
    {
        setAutoDelete(true);
    }

    void run() override
    {
        for (const QPointer<ClientThread> &p : m_targets) {
            if (p)
                p->queueMessage(m_obj);
        }
    }

private:
    QList<QPointer<ClientThread>> m_targets;
    QJsonObject m_obj;
};

#endif
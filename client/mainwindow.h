#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QJsonObject>

class QCloseEvent;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void on_btnLogin_clicked();
    void on_btnSend_clicked();
    void on_btnExit_clicked();
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onErrorOccurred(QAbstractSocket::SocketError);

private:
    void sendJson(const QJsonObject &obj);
    void updateUserList(const QStringList &list);
    void setChatEnabled(bool enabled);
    void appendMessage(const QString &text);

    Ui::MainWindow *ui = nullptr;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_username;

    bool m_loggedIn = false;
    bool m_loginPending = false;
};

#endif
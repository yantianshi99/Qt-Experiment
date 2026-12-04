#include "mainwindow.h"
#include <QApplication>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

bool initDatabase() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("hospital.db");
    if (!db.open()) return false;

    QSqlQuery query;
    // 建 User 表
    query.exec("CREATE TABLE IF NOT EXISTS User (ID TEXT PRIMARY KEY, FULLNAME TEXT, USERNAME TEXT UNIQUE, PASSWORD TEXT)");
    // 建 Patient 表
    query.exec("CREATE TABLE IF NOT EXISTS Patient (ID TEXT PRIMARY KEY, ID_CARD TEXT, NAME TEXT, SEX INTEGER, DOB TEXT, HEIGHT REAL, WEIGHT REAL, MOBILEPHONE TEXT, AGE INTEGER, CREATEDTIMESTAMP TEXT)");

    // 插入默认管理员账号
    query.exec("INSERT OR IGNORE INTO User (ID, FULLNAME, USERNAME, PASSWORD) VALUES ('1', '管理员', 'admin', '123456')");

    // 插入两条测试患者数据
    query.exec("INSERT OR IGNORE INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES ('P001', '441900200001010000', '张三', 1, '2000-01-01', 175.0, 65.0, '13800000000', 24, '2026-12-04')");
    query.exec("INSERT OR IGNORE INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES ('P002', '441900200202020000', '李四', 0, '2002-02-02', 160.0, 50.0, '13900000000', 22, '2026-12-04')");

    return true;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    if (!initDatabase()) return -1;
    MainWindow w;
    w.show();
    return a.exec();
}
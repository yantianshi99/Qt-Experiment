#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // 默认显示第一页（登录页）
    ui->stackedWidget->setCurrentIndex(0);

    // 初始化患者表格模型 (View-Model)
    patientModel = new QSqlTableModel(this);
    patientModel->setTable("Patient");
    // 设置表头显示的中文名 (对应数据库中列的顺序)
    patientModel->setHeaderData(0, Qt::Horizontal, "ID");
    patientModel->setHeaderData(1, Qt::Horizontal, "身份证");
    patientModel->setHeaderData(2, Qt::Horizontal, "姓名");
    patientModel->setHeaderData(3, Qt::Horizontal, "性别");
    patientModel->setHeaderData(4, Qt::Horizontal, "出生日期");
    patientModel->setHeaderData(5, Qt::Horizontal, "身高");
    patientModel->setHeaderData(6, Qt::Horizontal, "体重");
    patientModel->setHeaderData(7, Qt::Horizontal, "手机号");

    patientModel->select();
    ui->tableView->setModel(patientModel); // 绑定到UI表格
}

MainWindow::~MainWindow()
{
    delete ui;
}

// 【登录按钮】
void MainWindow::on_btn_login_clicked()
{
    QString user = ui->edit_username->text().trimmed();
    QString pwd = ui->edit_password->text().trimmed();

    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "提示", "用户名和密码不能为空！");
        return;
    }

    QSqlQuery query;
    query.prepare("SELECT * FROM User WHERE USERNAME = :u AND PASSWORD = :p");
    query.bindValue(":u", user);
    query.bindValue(":p", pwd);

    if (query.exec() && query.next()) {
        QMessageBox::information(this, "成功", "登录成功！");
        ui->stackedWidget->setCurrentIndex(1); // 跳转主页
    } else {
        QMessageBox::warning(this, "失败", "用户名或密码错误！");
    }
}

// 【注册按钮】
void MainWindow::on_btn_register_clicked()
{
    QString user = ui->edit_username->text().trimmed();
    QString pwd = ui->edit_password->text().trimmed();

    if (user.isEmpty() || pwd.isEmpty()) {
        QMessageBox::warning(this, "提示", "请先输入用户名和密码！");
        return;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO User (ID, USERNAME, PASSWORD) VALUES (:id, :u, :p)");
    query.bindValue(":id", QString::number(QDateTime::currentMSecsSinceEpoch())); // 用时间戳做ID
    query.bindValue(":u", user);
    query.bindValue(":p", pwd);

    if (query.exec()) {
        QMessageBox::information(this, "成功", "注册成功，请登录！");
    } else {
        QMessageBox::critical(this, "失败", "注册失败，账号可能已存在！");
    }
}

// 【页面跳转】
void MainWindow::on_btn_patient_clicked() { ui->stackedWidget->setCurrentIndex(2); patientModel->select(); }
void MainWindow::on_btn_logout_home_clicked() { ui->stackedWidget->setCurrentIndex(0); }
void MainWindow::on_btn_back_patient_clicked() { ui->stackedWidget->setCurrentIndex(1); }

// 【查询患者】
void MainWindow::on_btn_search_clicked()
{
    QString kw = ui->edit_search->text().trimmed();
    if (kw.isEmpty()) {
        patientModel->setFilter(""); // 清空条件显示全部
    } else {
        patientModel->setFilter(QString("NAME LIKE '%%1%'").arg(kw)); // 模糊查询姓名
    }
    patientModel->select();
}

// 【添加患者】
void MainWindow::on_btn_add_clicked()
{
    patientModel->insertRow(patientModel->rowCount()); // 底部加空行
    ui->tableView->scrollToBottom(); // 滚到底部方便输入
}

// 【删除患者】
void MainWindow::on_btn_delete_clicked()
{
    int row = ui->tableView->currentIndex().row();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先在表格中选中一行！");
        return;
    }
    if (QMessageBox::question(this, "确认", "确定要删除该患者记录吗？") == QMessageBox::Yes) {
        patientModel->removeRow(row);
        patientModel->submitAll();
        patientModel->select();
        QMessageBox::information(this, "成功", "删除成功！");
    }
}

// 【保存修改】
void MainWindow::on_btn_save_clicked()
{
    if (patientModel->submitAll()) {
        QMessageBox::information(this, "成功", "数据已保存！");
        patientModel->select();
    } else {
        QMessageBox::critical(this, "失败", "保存失败：" + patientModel->lastError().text());
    }
}
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlTableModel>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btn_login_clicked();        // 登录
    void on_btn_register_clicked();     // 注册
    void on_btn_patient_clicked();      // 进患者管理
    void on_btn_logout_home_clicked();  // 回登录页
    void on_btn_back_patient_clicked(); // 患者页回主页
    void on_btn_search_clicked();       // 查询
    void on_btn_add_clicked();          // 添加
    void on_btn_delete_clicked();       // 删除
    void on_btn_save_clicked();         // 保存修改

private:
    Ui::MainWindow *ui;
    QSqlTableModel *patientModel;       // 数据库表格模型
};
#endif // MAINWINDOW_H
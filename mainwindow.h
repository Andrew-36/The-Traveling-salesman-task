#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "QTimer"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();
    int ms, sec, min;

private slots:
    void StartVetvey();
    void StartAnts();
    void StartOtjik();
    void StartJadny();
    void StartGenetik();
    void StartNeuro();

    void GenerateMatrix();

    void Solve();

    void TimerSlot();



private:
    Ui::MainWindow *ui;
};

#endif // MAINWINDOW_H

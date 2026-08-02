#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QThread>
#include <QProgressBar>
#include <QLabel>
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QSpinBox>

#include "filechanger.h"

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
    void onStartStopClicled();
    void onPauseResumeClicked();
    void onSelectSourcePath();
    void onSelectDestPath();
    void onTimerModeChanged(int index);
    void onFileChanged(const QString &fileName, bool success);
    void onProgressUpdated(int percent, const QString &fileName);
    void onStatusMessage(const QString &message);
    void onErrorOccured(const QString &error);
    void onChaningFinished();
    void updateUIState();

private:
    Ui::MainWindow *ui;
    FileChanger *m_changer;

    QPushButton *m_startStopButton;
    QPushButton *m_pauseResumeButton;
    QProgressBar *m_progressBar;
    QLabel *m_statusLabel;
    QPlainTextEdit *m_logText;

    QLineEdit *m_sourcePathEdit;
    QLineEdit *m_destPathEdit;
    QLineEdit *m_maskEdit;
    QLineEdit *m_keyEdit;
    QCheckBox *m_deleteSourceCheck;
    QCheckBox *m_overwriteCheck;
    QComboBox *m_timerCombo;
    QSpinBox *m_intervalSpin;

    bool m_isRunning;
    bool m_isPaused;

    void setupUI();
    void setupConnections();
    void logMessage(const QString &msg);
    void showError(const QString &msg);

};
#endif // MAINWINDOW_H

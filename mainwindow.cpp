#include "mainwindow.h"
#include "./ui_mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
#include <QFileDialog>
#include <QDateTime>
#include <QScrollBar>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_isRunning(false)
    , m_isPaused(false)
{
    ui->setupUi(this);

    setupUI();
    m_changer = new FileChanger();
    setupConnections();
    updateUIState();

}

MainWindow::~MainWindow()
{
    if (m_changer) {
        m_changer->stopChanging();
    }
    delete ui;
}

void MainWindow::onStartStopClicled()
{
    if (!m_isRunning) {
        m_isRunning = true;
        m_isPaused = false;
        m_startStopButton->setText("Стоп");
        m_pauseResumeButton->setEnabled(true);
        m_pauseResumeButton->setText("Пауза");

        m_changer->setSourcePath(m_sourcePathEdit->text());
        m_changer->setDestPath(m_destPathEdit->text());
        m_changer->setFileMask(m_maskEdit->text());

        bool ok;
        quint64 key = m_keyEdit->text().toULongLong(&ok, 16);
        if (!ok) {
            showError("Неверный формат XOR ключа");
            m_isRunning = false;
            updateUIState();
            return;
        }
        m_changer->setXorKey(key);

        m_changer->setDeleteSource(m_deleteSourceCheck->isChecked());
        m_changer->setOverwriteMode(m_overwriteCheck->isChecked());

        if (m_timerCombo->currentIndex() == 1) {
            m_changer->setTimerInterval(m_intervalSpin->value());
        } else {
            m_changer->setTimerInterval(0);
        }

        m_progressBar->setValue(0);
        logMessage("Начало обработки...");
        m_changer->startChanging();
    } else {
        m_changer->stopChanging();
        m_isRunning = false;
        m_isPaused = false;
        updateUIState();

        m_progressBar->setValue(0);
        m_statusLabel->setText("Остановлено");

        logMessage("Обработка остановлена пользователем");
    }
}

void MainWindow::onPauseResumeClicked()
{
    if (m_isPaused) {
        m_changer->resumeChanging();
        m_isPaused = false;
        m_pauseResumeButton->setText("Пауза");
    } else {
        m_changer->pauseChanging();
        m_isPaused = true;
        m_pauseResumeButton->setText("Продолжить");
    }
}

void MainWindow::onSelectSourcePath()
{
    QString path = QFileDialog::getExistingDirectory(this, "Выберите исходную папку", m_sourcePathEdit->text());
    if (!path.isEmpty()) {
        m_sourcePathEdit->setText(path);
    }
}

void MainWindow::onSelectDestPath()
{
    QString path = QFileDialog::getExistingDirectory(this, "Выберите папку назначения", m_destPathEdit->text());
   if (!path.isEmpty()) {
       m_destPathEdit->setText(path);
       QDir dir(path);
       if (!dir.exists()) {
           dir.mkpath(".");
       }
   }
}

void MainWindow::onTimerModeChanged(int index)
{
    m_intervalSpin->setEnabled(index == 1);
}

void MainWindow::onFileChanged(const QString &fileName, bool success)
{
    QString status = success ? "✓" : "✗";
    logMessage(QString("%1 %2").arg(status).arg(fileName));
}

void MainWindow::onProgressUpdated(int percent, const QString &fileName)
{
    m_progressBar->setValue(percent);
    m_statusLabel->setText(QString("Обработка: %1% - %2").arg(percent).arg(fileName));
}

void MainWindow::onStatusMessage(const QString &message)
{
    logMessage(message);
}

void MainWindow::onErrorOccured(const QString &error)
{
    showError(error);
    logMessage("ОШИБКА: " + error);

    m_isRunning = false;
    m_isPaused = false;
    updateUIState();

    m_progressBar->setValue(0);
    m_statusLabel->setText("Ошибка");
}

void MainWindow::onChaningFinished()
{
    m_isRunning = false;
    m_isPaused = false;
    updateUIState();


//    m_progressBar->reset();

    QTimer::singleShot(100, this, [this]() {
        m_progressBar->setValue(0);
        m_statusLabel->setText("Готов");
    });

}

void MainWindow::updateUIState()
{
    m_startStopButton->setText(m_isRunning ? "Стоп" : "Старт");
    m_pauseResumeButton->setEnabled(m_isRunning);
    if (!m_isRunning) {
        m_pauseResumeButton->setText("Пауза");
    }
    m_sourcePathEdit->setEnabled(!m_isRunning);
    m_destPathEdit->setEnabled(!m_isRunning);
    m_maskEdit->setEnabled(!m_isRunning);
    m_keyEdit->setEnabled(!m_isRunning);
    m_deleteSourceCheck->setEnabled(!m_isRunning);
    m_overwriteCheck->setEnabled(!m_isRunning);
    m_timerCombo->setEnabled(!m_isRunning);
    m_intervalSpin->setEnabled(!m_isRunning && m_timerCombo->currentIndex() == 1);
}

void MainWindow::setupUI()
{
    setWindowTitle("XOR File Changing");
    setMinimumSize(800, 600);
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    QHBoxLayout *sourceLayout = new QHBoxLayout();
    sourceLayout->addWidget(new QLabel("Исходная папка:"));
    m_sourcePathEdit = new QLineEdit(QDir::currentPath());
    sourceLayout->addWidget(m_sourcePathEdit);
    QPushButton *sourceBtn = new QPushButton("Обзор ...");
    connect(sourceBtn, &QPushButton::clicked, this, &MainWindow::onSelectSourcePath);
    sourceLayout->addWidget(sourceBtn);
    mainLayout->addLayout(sourceLayout);

    QHBoxLayout *destLayout = new QHBoxLayout();
    destLayout->addWidget(new QLabel("Папка назначения:"));
    m_destPathEdit = new QLineEdit(QDir::currentPath() + "/output");
    destLayout->addWidget(m_destPathEdit);
    QPushButton *destBtn = new QPushButton("Обзор ...");
    connect(destBtn, &QPushButton::clicked, this, &MainWindow::onSelectDestPath);
    destLayout->addWidget(destBtn);
    mainLayout->addLayout(destLayout);

    QHBoxLayout *maskLayout = new QHBoxLayout();
    maskLayout->addWidget(new QLabel("Маска файлов:"));
    m_maskEdit = new QLineEdit("*.txt");
    maskLayout->addWidget(m_maskEdit);
    mainLayout->addLayout(maskLayout);

    QHBoxLayout *keyLayout = new QHBoxLayout();
    keyLayout->addWidget(new QLabel("XOR ключ (hex, 16 символов):"));
    m_keyEdit = new QLineEdit("1234567890ABCDEF");
    m_keyEdit->setMaxLength(16);
//    m_keyEdit->setValidator(new QRegExpValidator(QRegExp("[0-9A-Fa-f]{0, 16}"), this));
    keyLayout->addWidget(m_keyEdit);
    mainLayout->addLayout(keyLayout);

    QHBoxLayout *optionsLayout = new QHBoxLayout();
    m_deleteSourceCheck = new QCheckBox("Удалять исходные файлы");
    optionsLayout->addWidget(m_deleteSourceCheck);
    m_overwriteCheck = new QCheckBox("Перезаписывать выходные файлы");
    m_overwriteCheck->setChecked(true);
    optionsLayout->addWidget(m_overwriteCheck);
    mainLayout->addLayout(optionsLayout);

    QHBoxLayout *timerLayout = new QHBoxLayout();
    timerLayout->addWidget(new QLabel("Режим:"));
    m_timerCombo = new QComboBox();
    m_timerCombo->addItem("Разовый запуск", 0);
    m_timerCombo->addItem("По таймеру", 1);
    timerLayout->addWidget(m_timerCombo);
    timerLayout->addWidget(new QLabel("Интервал (мс):"));
    m_intervalSpin = new QSpinBox();
    m_intervalSpin->setRange(100, 60 * 1e3);
    m_intervalSpin->setValue(1e3);
    m_intervalSpin->setEnabled(false);
    timerLayout->addWidget(m_intervalSpin);
    timerLayout->addStretch();
    mainLayout->addLayout(timerLayout);

    connect(m_timerCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(onTimerModeChanged(int)));

    QHBoxLayout *controlLayout = new QHBoxLayout();
    m_startStopButton = new QPushButton("Старт");
    m_startStopButton->setFixedWidth(100);
    controlLayout->addWidget(m_startStopButton);
    m_pauseResumeButton = new QPushButton("Пауза");
    m_pauseResumeButton->setFixedWidth(100);
    controlLayout->addWidget(m_pauseResumeButton);
    controlLayout->addStretch();
    m_statusLabel = new QLabel("Готов к работе");
    controlLayout->addWidget(m_statusLabel);
    mainLayout->addLayout(controlLayout);

    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    mainLayout->addWidget(m_progressBar);

    m_logText = new QPlainTextEdit();
    m_logText->setReadOnly(true);
    m_logText->setMaximumHeight(200);
    mainLayout->addWidget(m_logText);

}

void MainWindow::setupConnections()
{
    connect(m_startStopButton, &QPushButton::clicked, this, &MainWindow::onStartStopClicled);
    connect(m_pauseResumeButton, &QPushButton::clicked, this, &MainWindow::onPauseResumeClicked);
    connect(m_changer, &FileChanger::progressUpdated, this, &MainWindow::onProgressUpdated);
   connect(m_changer, &FileChanger::fileChanged, this, &MainWindow::onFileChanged);
    connect(m_changer, &FileChanger::statusMessage, this, &MainWindow::onStatusMessage);
    connect(m_changer, &FileChanger::errorOccured, this, &MainWindow::onErrorOccured);
    connect(m_changer, &FileChanger::changingFinished, this, &MainWindow::onChaningFinished);
}

void MainWindow::logMessage(const QString &msg)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    m_logText->appendPlainText(QString("[%1] %2").arg(timestamp).arg(msg));
    m_logText->verticalScrollBar()->setValue(
    m_logText->verticalScrollBar()->maximum());
}

void MainWindow::showError(const QString &msg)
{
    QMessageBox::critical(this, "Ошибка", msg);
}


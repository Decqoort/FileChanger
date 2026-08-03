#include "filechanger.h"
#include <QDir>
#include <QCoreApplication>
#include <QFile>
#include <QDataStream>
#include <QtConcurrent/QtConcurrent>

FileChanger::FileChanger(QObject *parent)
    : QObject(parent)
    , m_xorKey(0)
    , m_deleteSource(false)
    , m_overwrite(true)
    , m_timerInterval(0)
    , m_running(false)
    , m_paused(false)
    , m_timer(nullptr)
{
    moveToThread(&m_workerThread);
    connect(&m_workerThread, &QThread::started, this, &FileChanger::doChanging);
    connect(this, &FileChanger::startWork, this, &FileChanger::doChanging);
}

FileChanger::~FileChanger()
{
    stopChanging();
    if (m_timer) {
        delete m_timer;
        m_timer = nullptr;
    }
    m_workerThread.quit();
    m_workerThread.wait();
}

void FileChanger::setSourcePath(const QString &path)
{
    m_sourcePath = path;
}

void FileChanger::setDestPath(const QString &path)
{
    m_destPath = path;
}

void FileChanger::setFileMask(const QString &mask)
{
    m_fileMask = mask;
}

void FileChanger::setXorKey(quint64 key)
{
    m_xorKey = reverseBytes(key);
}

void FileChanger::setDeleteSource(bool deleteSource)
{
    m_deleteSource = deleteSource;
}

void FileChanger::setOverwriteMode(bool overwrite)
{
    m_overwrite = overwrite;
}

void FileChanger::setTimerInterval(int ms)
{
    m_timerInterval = ms;
}

void FileChanger::startChanging()
{
    if (m_running) return;
    m_running = true;
    m_paused = false;
    m_changedFiles.clear();
    m_pendingFiles.clear();

    emit statusMessage(tr("Начало обработки..."));

    if (!m_workerThread.isRunning()) {
        m_workerThread.start();
    } else {
        emit startWork();
    }
}

void FileChanger::stopChanging()
{
    if (!m_running) return;
    m_running = false;
    m_paused = false;
    if (m_timer) {
        QMetaObject::invokeMethod(m_timer, "stop", Qt::QueuedConnection);
    }
    m_waitCondition.wakeAll();

    emit statusMessage(tr("Остановка обработки..."));
}

void FileChanger::pauseChanging()
{
    if (m_running && !m_paused) {
        m_paused = true;
        emit statusMessage(tr("Обработка приостановлена"));
    }
}

void FileChanger::resumeChanging()
{
    if (m_running && m_paused) {
        m_paused = false;
        m_waitCondition.wakeAll();
        emit statusMessage(tr("Обработка возобновлена"));
    }
}

void FileChanger::onTimerTriggered()
{
    emit statusMessage(tr("Проверка новых файлов ..."));
    changeFiles();
}

void FileChanger::doChanging()
{
    if (m_timerInterval > 0) {
            if (!m_timer) {
                m_timer = new QTimer(this);
                m_timer->setSingleShot(false);
                connect(m_timer, &QTimer::timeout, this, &FileChanger::onTimerTriggered);
            }

            if (!m_timer->isActive()) {
                m_timer->start(m_timerInterval);
                emit statusMessage(tr("Запущен режим по таймеру, интервал %1 мс").arg(m_timerInterval));
            }
        }

        changeFiles();
}

void FileChanger::changeFiles()
{
    if (!m_running) return;

    QDir dir(m_sourcePath);
    if (!dir.exists()) {
        emit errorOccured(tr("Исходная папка не существует: %1").arg(m_sourcePath));
        m_running = false;
        emit changingFinished();
        return;
    }

    QStringList filters;
    if (m_fileMask.isEmpty()) {
        filters << "*.*";
    } else {
        filters << m_fileMask;
    }

    QFileInfoList files = dir.entryInfoList(filters, QDir::Files);
    m_pendingFiles = files;

    if (files.isEmpty()) {
        emit statusMessage(tr("Файлы не найдены"));
        emit changingFinished();
        m_running = false;
        return;
    }

    emit statusMessage(tr("Файлов найдено: %1").arg(files.size()));
    int processed = 0;

    for (const QFileInfo &fileName: files) {
        if (!m_running) break;

        while (m_paused && m_running) {
            QThread::msleep(100);
        }

        if (!m_running) break;

        QString inputPath = m_sourcePath + "/" + fileName.fileName();
        QString outputPath = generateOutputPath(inputPath);

        bool success = changeFile(inputPath, outputPath);

        if (success) {
            m_changedFiles << fileName.fileName();

            if (m_deleteSource) {
            QFile::remove(inputPath);
            }
        }

        processed ++;
        int percent = (processed * 100) / files.size();
        emit progressUpdated(percent, fileName.fileName());
        emit fileChanged(fileName.fileName(), success);
    }

    emit statusMessage(tr(" Обработано: %1 из %2")
                       .arg(m_changedFiles.size())
                       .arg(files.size())
                       );

    if (m_timerInterval == 0) {
        m_running = false;
        emit changingFinished();
        emit statusMessage(tr("Обработка завершена"));
    }
}

bool FileChanger::changeFile(const QString &inputPath, const QString &outputPath)
{
    QFile inputFile(inputPath);
    QFile outputFile(outputPath);

    if (!inputFile.open(QIODevice::ReadOnly)) {
        emit errorOccured(tr("Не удалось открыть входной файл: %1").arg(inputFile.errorString()));
        return false;
    }

    quint64 fileSize = inputFile.size();
    quint64 processed = 0;
    const quint64 bufferSize = 128 * 1024 * 1024;

    if (!outputFile.open(QIODevice::WriteOnly)) {
        emit errorOccured(tr("Не удалось создать выходной файл: %1").arg(outputFile.errorString()));
        return false;
    }

    QByteArray buffer;
    buffer.resize(bufferSize);

    m_progressedTimer.start();

    while (!inputFile.atEnd() && m_running) {
        while (m_paused && m_running) {
            QThread::msleep(100);
        }

        if (!m_running) break;

        quint64 bytesRead = inputFile.read(buffer.data(), bufferSize);
        if (bytesRead <= 0) break;

        quint64 *data = reinterpret_cast<quint64*>(buffer.data());
        int numElements = bytesRead / sizeof(quint64);
        for (int i = 0; i < numElements; ++i) {
            data[i] ^= m_xorKey;
        }

        int remainig = bytesRead % sizeof(quint64);
        if (remainig > 0) {
            quint8 *bytesData = reinterpret_cast<quint8*>(buffer.data() + bytesRead - remainig);
            quint64 lastBlock = 0;
            memcpy(&lastBlock, bytesData, remainig);
            lastBlock ^= m_xorKey;
            memcpy(bytesData, &lastBlock, remainig);
        }

        quint64 written = outputFile.write(buffer.constData(), bytesRead);
        if (written != bytesRead) {
            emit errorOccured(tr("Ошибка записи в файл"));
            inputFile.close();
            outputFile.close();
            return false;
        }

        processed += bytesRead;

        if (m_progressedTimer.elapsed() > 100) {
            int percent = (processed * 100) / fileSize;
            emit progressUpdated(percent, QFileInfo(inputPath).fileName());
            m_progressedTimer.restart();

        }
    }

    inputFile.close();
    outputFile.close();

    if (!m_running) {
        outputFile.remove();
        return false;
    }

    return true;
}

QString FileChanger::generateOutputPath(const QString &inputPath)
{
    QFileInfo info(inputPath);
    QString baseName = info.baseName();
    QString suffix = info.suffix();

    QString outputPath = m_destPath + "/" + baseName + "." + suffix;

    if (!m_overwrite) {
        int counter = 1;
        while (QFile::exists(outputPath)) {
            outputPath = m_destPath + "/" + baseName + "_" + QString::number(counter) + "." + suffix;
            counter ++;
        }
    }

    return outputPath;
}

quint64 FileChanger::reverseBytes(quint64 value)
{
    QByteArray bytes = QByteArray::fromHex(QString::number(value, 16).toUtf8());
    std::reverse(bytes.begin(), bytes.end());
    return bytes.toHex().toULongLong(nullptr, 16);
}

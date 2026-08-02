#ifndef FILECHANGER_H
#define FILECHANGER_H

#include <QObject>
#include <QMutex>
#include <QWaitCondition>
#include <QTimer>
#include <QThread>
#include <QElapsedTimer>
#include <QFileInfoList>

class FileChanger : public QObject
{
    Q_OBJECT
public:
    explicit FileChanger(QObject *parent = nullptr);
    ~FileChanger();

    void setSourcePath(const QString &path);
    void setDestPath(const QString &path);
    void setFileMask(const QString &mask);
    void setXorKey(quint64 key);
    void setDeleteSource(bool deleteSource);
    void setOverwriteMode(bool overwrite);
    void setTimerInterval(int ms);

public slots:
    void startChanging();
    void stopChanging();
    void pauseChanging();
    void resumeChanging();
//    bool isPaused() const;
//    bool isRunning() const;
//    void changeSingleFile(const QString &filePath);

signals:
    void progressUpdated(int percent, const QString &filename);
    void fileChanged(const QString &filename, bool success);
    void changingFinished();
    void statusMessage(const QString &message);
    void errorOccured(const QString &error);
    void startWork();

private slots:
    void onTimerTriggered();
    void doChanging();

private:
    bool changeFile(const QString &inputPath, const QString &outputPath);
    void changeFiles();
    QString generateOutputPath(const QString &inputPath);
    quint64 reverseBytes(quint64 value);

    QString m_sourcePath;
    QString m_destPath;
    QString m_fileMask;
    quint64 m_xorKey;
    bool m_deleteSource;
    bool m_overwrite;
    int m_timerInterval;

    volatile bool m_running;
    volatile bool m_paused;
    QMutex m_mutex;
    QWaitCondition m_waitCondition;
    QTimer *m_timer;
    QElapsedTimer m_progressedTimer;

    QStringList m_changedFiles;
    QList<QFileInfo> m_pendingFiles;

    QThread m_workerThread;

};

#endif // FILECHANGER_H

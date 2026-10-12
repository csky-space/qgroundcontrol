#ifndef TESTRECORD_H
#define TESTRECORD_H

#include <QObject>
#include <QHash>
#include <QVariantList>
#include <QLoggingCategory>

#include "MessageStats.h"

Q_DECLARE_LOGGING_CATEGORY(DataLossTesterLog)

class TestRecord : public QObject {
    Q_OBJECT
public:
    explicit TestRecord(QObject* parent = nullptr);

    Q_PROPERTY(QVariantList messagesStats            READ messagesStats            NOTIFY messagesStatsChanged)
    Q_PROPERTY(qint32       packetsSent              READ packetsSent              NOTIFY packetsSentChanged)
    Q_PROPERTY(qint32       packetsReceived          READ packetsReceived          NOTIFY packetsReceivedChanged)
    Q_PROPERTY(qint64       bytesSent                READ bytesSent                NOTIFY bytesSentChanged)
    Q_PROPERTY(qint64       bytesReceived            READ bytesReceived            NOTIFY bytesReceivedChanged)
    Q_PROPERTY(qint32       packetsLost              READ packetsLost              NOTIFY packetsLostChanged)
    Q_PROPERTY(qint32       waitTimeouts             READ waitTimeouts             NOTIFY waitTimeoutsChanged)
    Q_PROPERTY(qint32       packetsLostBySequence    READ packetsLostBySequence    NOTIFY packetsLostBySequenceChanged)
    Q_PROPERTY(double       elapsedSeconds           READ elapsedSeconds           NOTIFY elapsedSecondsChanged)
    Q_PROPERTY(quint32      unexpectedTotal          READ unexpectedTotal          NOTIFY unexpectedTotalChanged)
    Q_PROPERTY(double       packetsSentPerSec        READ packetsSentPerSec        NOTIFY speedStatsChanged)
    Q_PROPERTY(double       packetsReceivedPerSec    READ packetsReceivedPerSec    NOTIFY speedStatsChanged)
    Q_PROPERTY(double       bytesSentPerSec          READ bytesSentPerSec          NOTIFY speedStatsChanged)
    Q_PROPERTY(double       bytesReceivedPerSec      READ bytesReceivedPerSec      NOTIFY speedStatsChanged)

    QVariantList messagesStats() const;
    qint32  packetsSent() const;
    qint32  packetsReceived() const;
    qint64  bytesSent() const;
    qint64  bytesReceived() const;
    qint32  packetsLost() const;
    qint32  waitTimeouts() const;
    qint32  packetsLostBySequence() const;
    double  elapsedSeconds() const;
    quint32 unexpectedTotal() const;
    double  packetsSentPerSec() const;
    double  packetsReceivedPerSec() const;
    double  bytesSentPerSec() const;
    double  bytesReceivedPerSec() const;

    MessageStats* getOrCreate(quint32 msgid, const QString& name = QString());
    MessageStats* find(quint32 msgid) const;
    const QVector<MessageStats*>& all() const;

    void incrementPacketsSent();
    void incrementPacketsReceived(qint32 count = 1);
    void addBytesSent(qint64 bytes);
    void addBytesReceived(qint64 bytes);
    void incrementPacketsLost();
    void incrementWaitTimeouts();
    void incrementPacketsLostBySequence(qint32 count = 1);
    void setElapsedSeconds(double s);
    void recordSpeedSample(qint64 timeMs);

    void reset();
    void finalizeAll();

signals:
    void messagesStatsChanged();
    void packetsSentChanged();
    void packetsReceivedChanged();
    void bytesSentChanged();
    void bytesReceivedChanged();
    void packetsLostChanged();
    void waitTimeoutsChanged();
    void packetsLostBySequenceChanged();
    void elapsedSecondsChanged();
    void unexpectedTotalChanged();
    void speedStatsChanged();

private:
    struct SpeedSample {
        qint64 timeMs          = 0;
        qint32 packetsSent     = 0;
        qint32 packetsReceived = 0;
        qint64 bytesSent       = 0;
        qint64 bytesReceived   = 0;
    };

    QHash<quint32, MessageStats*> _byId;
    QVector<MessageStats*>        _ordered;

    qint32  _packetsSent           = 0;
    qint32  _packetsReceived       = 0;
    qint64  _bytesSent             = 0;
    qint64  _bytesReceived         = 0;
    qint32  _packetsLost           = 0;
    qint32  _waitTimeouts          = 0;
    qint32  _packetsLostBySequence = 0;
    double  _elapsedSeconds        = 0.0;

    static constexpr qint64 _speedWindowMs = 5000;
    QVector<SpeedSample>    _speedHistory;
};

#endif // TESTRECORD_H

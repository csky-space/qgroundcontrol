#ifndef C_DATA_LOSS_TESTER_H
#define C_DATA_LOSS_TESTER_H

#include <functional>

#include <QLoggingCategory>
#include <QObject>
#include <QVariant>
#include <QQmlEngine>
#include <QTcpSocket>
#include <QTimer>
#include <QVector>

#include "QGCToolbox.h"
#include "QGCMAVLink.h"

Q_DECLARE_LOGGING_CATEGORY(DataLossTesterLog)

class TestMessageInfo : public QObject {
    Q_OBJECT

public:
    TestMessageInfo(QString name, std::function<void(mavlink_message_t&)> packCallback);

    Q_PROPERTY(QString name           READ name                                                            CONSTANT)
    Q_PROPERTY(quint32 sent           READ sent                               NOTIFY sentChanged                   )
    Q_PROPERTY(quint32 received       READ received                           NOTIFY receivedChanged               )
    Q_PROPERTY(quint32 seqLost        READ seqLost                            NOTIFY seqLostChanged                )
    Q_PROPERTY(quint32 timeoutLost    READ timeoutLost                        NOTIFY timeoutLostChanged            )
    Q_PROPERTY(double  rttAvgMs       READ rttAvgMs                           NOTIFY rttAvgMsChanged               )
    Q_PROPERTY(double  rttP50Ms       READ rttP50Ms                           NOTIFY rttPercentilesChanged         )
    Q_PROPERTY(double  rttP95Ms       READ rttP95Ms                           NOTIFY rttPercentilesChanged         )
    Q_PROPERTY(double  rttP99Ms       READ rttP99Ms                           NOTIFY rttPercentilesChanged         )
    Q_PROPERTY(double  rttMaxMs       READ rttMaxMs                           NOTIFY rttPercentilesChanged         )
    Q_PROPERTY(bool    active         READ active         WRITE setActive     NOTIFY activeChanged                 )

    QString name() const;
    quint32 sent() const;
    quint32 received() const;
    quint32 seqLost() const;
    quint32 timeoutLost() const;
    double  rttAvgMs() const;
    double  rttP50Ms() const;
    double  rttP95Ms() const;
    double  rttP99Ms() const;
    double  rttMaxMs() const;
    bool    active() const;

    void setActive(bool state);

    void resetStatictics();
    void incrementSent();
    void incrementReceived();
    void incrementSeqLost();
    void incrementTimeoutLost();
    void addRttSample(double ms);

    void packMessage(mavlink_message_t& msg);
    void finalizeRttStatistics();

signals:
    void sentChanged();
    void receivedChanged();
    void seqLostChanged();
    void timeoutLostChanged();
    void rttAvgMsChanged();
    void rttPercentilesChanged();
    void activeChanged();

private:
    QString _name = "UNDEFINED";
    quint32 _sent = 0;
    quint32 _received = 0;
    quint32 _seqLost = 0;
    quint32 _timeoutLost = 0;
    bool    _active = true;

    QVector<double> _rttSamples;
    double  _rttSumMs = 0.0;
    quint32 _rttCount = 0;
    bool    _rttPercentilesValid = false;
    double  _rttP50Ms = 0.0;
    double  _rttP95Ms = 0.0;
    double  _rttP99Ms = 0.0;
    double  _rttMaxMs = 0.0;

    std::function<void(mavlink_message_t&)> _packCallback = nullptr;
};

Q_DECLARE_METATYPE(TestMessageInfo*)

class DataLossTester : public QGCTool {
    Q_OBJECT

public:
    DataLossTester(QGCApplication* app, QGCToolbox* toolbox);
    virtual ~DataLossTester();

    virtual void setToolbox(QGCToolbox *toolbox);

    Q_PROPERTY(QString       address                  READ address                  WRITE setAddress             NOTIFY addressChanged)
    Q_PROPERTY(quint16       port                     READ port                     WRITE setPort                NOTIFY portChanged)
    Q_PROPERTY(quint32       packetsPerTest           READ packetsPerTest           WRITE setPacketsPerTest      NOTIFY packetsPerTestChanged)
    Q_PROPERTY(quint32       sendInterval             READ sendInterval             WRITE setSendInterval        NOTIFY sendIntervalChanged)
    Q_PROPERTY(quint32       waitInterval             READ waitInterval             WRITE setWaitInterval        NOTIFY waitIntervalChanged)
    Q_PROPERTY(bool          shouldWait               READ shouldWait               WRITE setShouldWait          NOTIFY shouldWaitChanged)
    Q_PROPERTY(bool          isLowLatencyMode         READ isLowLatencyMode         WRITE setIsLowLatencyMode    NOTIFY isLowLatencyModeChanged)
    Q_PROPERTY(qint32        packetsSent              READ packetsSent                                           NOTIFY packetsSentChanged)
    Q_PROPERTY(qint32        packetsReceived          READ packetsReceived                                       NOTIFY packetsReceivedChanged)
    Q_PROPERTY(qint64        bytesSent                READ bytesSent                                             NOTIFY bytesSentChanged)
    Q_PROPERTY(qint64        bytesReceived            READ bytesReceived                                         NOTIFY bytesReceivedChanged)
    Q_PROPERTY(qint32        packetsLost              READ packetsLost                                           NOTIFY packetsLostChanged)
    Q_PROPERTY(qint32        waitTimeouts             READ waitTimeouts                                          NOTIFY waitTimeoutsChanged)
    Q_PROPERTY(qint32        packetsLostBySequence    READ packetsLostBySequence                                 NOTIFY packetsLostBySequenceChanged)
    Q_PROPERTY(bool          connected                READ connected                                             NOTIFY connectedChanged)
    Q_PROPERTY(bool          allMessagesEnabled       READ allMessagesEnabled                                    NOTIFY allMessagesEnabledChanged)
    Q_PROPERTY(QVariantList  messagesModel            READ messagesModel                                         NOTIFY messagesModelChanged)
    Q_PROPERTY(double        elapsedSeconds           READ elapsedSeconds                                        NOTIFY elapsedSecondsChanged)

    QString      address() const;
    quint16      port() const;
    quint32      packetsPerTest() const;
    quint32      sendInterval() const;
    quint32      waitInterval() const;
    bool         shouldWait() const;
    bool         isLowLatencyMode() const;
    qint32       packetsSent() const;
    qint32       packetsReceived() const;
    qint64       bytesSent() const;
    qint64       bytesReceived() const;
    qint32       packetsLost() const;
    qint32       waitTimeouts() const;
    qint32       packetsLostBySequence() const;
    bool         connected() const;
    bool         allMessagesEnabled() const;
    QVariantList messagesModel() const;
    double       elapsedSeconds() const;

    void setAddress(QString address);
    void setPort(quint16 port);
    void setPacketsPerTest(quint32 count);
    void setSendInterval(quint32 ms);
    void setWaitInterval(quint32 ms);
    void setShouldWait(bool state);
    void setIsLowLatencyMode(bool state);

    Q_INVOKABLE void startSendingMessages();
    Q_INVOKABLE void stopSendingMessages();
    Q_INVOKABLE void setAllMessagesEnabled(bool enabled);

signals:
    void addressChanged();
    void portChanged();
    void packetsPerTestChanged();
    void sendIntervalChanged();
    void waitIntervalChanged();
    void shouldWaitChanged();
    void isLowLatencyModeChanged();
    void packetsSentChanged();
    void packetsReceivedChanged();
    void bytesSentChanged();
    void bytesReceivedChanged();
    void packetsLostChanged();
    void waitTimeoutsChanged();
    void packetsLostBySequenceChanged();
    void connectedChanged();
    void allMessagesEnabledChanged();
    void messagesModelChanged();
    void elapsedSecondsChanged();

private slots:
    void _onReadyRead();
    void _onSocketDisconnected();
    void _onSocketError(QAbstractSocket::SocketError error);
    void _onSendMessageTimeout();
    void _onWaitResponseTimeout();
    void _onMessageEnabledChanged();

private:
    QTimer _sendMessagesTimer;
    QTimer _waitResponseTimer;
    QTimer _disconnectTimer;
    bool   _shouldWaitForResponse = false;
    bool   _isWaitingForResponse = false;
    bool   _isLowLatencyMode = true;
    quint32 _sendInterval = 10;
    quint32 _waitResponseInterval = 200;
    quint32 _disconnectInterval = 1000;
    quint32 _packetsPerTest = 1000;
    quint32 _testPacketsSent = 0;

    QTcpSocket* _socket        = nullptr;
    QByteArray  _rxBuffer;
    bool        _connected     = false;

    QString _address           = "127.0.0.1";
    quint16 _port              = 9000;
    qint32  _packetsSent       = 0;
    qint32  _packetsReceived   = 0;
    qint64  _bytesSent         = 0;
    qint64  _bytesReceived     = 0;
    qint32  _packetsLost       = 0;
    qint32  _waitTimeouts      = 0;
    qint32  _packetsLostBySequence = 0;

    struct SentPacket {
        quint8 seq = 0;
        TestMessageInfo* info = nullptr;
        qint64 sentTimeMs = 0;
    };
    QVector<SentPacket> _sentPackets;
    quint32 _nextExpectedIdx = 0;

    quint8  _expectedResponseSeq = 0;
    quint32 _testPacketsReceived = 0;
    bool    _endReconciled       = false;

    uint32_t _msgTypeIndex = 0;

    QVariantList _messagesModel;
    QVector<TestMessageInfo*> _messages;
    TestMessageInfo* _expectedInfo = nullptr;

    QElapsedTimer _testElapsedTimer;
    QTimer        _statsUpdateTimer;
    double        _elapsedSeconds    = 0.0;

    void _connectToServer();
    void _disconnectFromServer();

    void _sendNextMessage();
    void _stopSendingMessages();
    void _reconcileSequenceAtEnd();
    void _onStatsUpdateTimeout();

    TestMessageInfo* _nextEnabledMessage();
};

#endif // C_DATA_LOSS_TESTER_H

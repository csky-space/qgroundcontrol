#ifndef C_DATA_LOSS_TESTER_H
#define C_DATA_LOSS_TESTER_H

#include <QLoggingCategory>
#include <QObject>
#include <QVariant>
#include <QQmlEngine>
#include <QTimer>
#include <QVector>

#include "QGCToolbox.h"

#include "DataLossTransport.h"
#include "TestMessageInfo.h"

Q_DECLARE_LOGGING_CATEGORY(DataLossTesterLog)

class DataLossTester : public QGCTool {
    Q_OBJECT

public:
    enum TransportType {
        TcpTransport = 0,
        UdpTransport = 1
    };
    Q_ENUM(TransportType)

    DataLossTester(QGCApplication* app, QGCToolbox* toolbox);
    virtual ~DataLossTester();

    virtual void setToolbox(QGCToolbox *toolbox);

    Q_PROPERTY(TransportType transportType            READ transportType            WRITE setTransportType       NOTIFY transportTypeChanged)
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
    Q_PROPERTY(double        packetsSentPerSec        READ packetsSentPerSec                                     NOTIFY speedStatsChanged)
    Q_PROPERTY(double        packetsReceivedPerSec    READ packetsReceivedPerSec                                 NOTIFY speedStatsChanged)
    Q_PROPERTY(double        bytesSentPerSec          READ bytesSentPerSec                                       NOTIFY speedStatsChanged)
    Q_PROPERTY(double        bytesReceivedPerSec      READ bytesReceivedPerSec                                   NOTIFY speedStatsChanged)

    TransportType transportType() const;
    QString       address() const;
    quint16       port() const;
    quint32       packetsPerTest() const;
    quint32       sendInterval() const;
    quint32       waitInterval() const;
    bool          shouldWait() const;
    bool          isLowLatencyMode() const;
    qint32        packetsSent() const;
    qint32        packetsReceived() const;
    qint64        bytesSent() const;
    qint64        bytesReceived() const;
    qint32        packetsLost() const;
    qint32        waitTimeouts() const;
    qint32        packetsLostBySequence() const;
    bool          connected() const;
    bool          allMessagesEnabled() const;
    QVariantList  messagesModel() const;
    double        elapsedSeconds() const;
    double        packetsSentPerSec() const;
    double        packetsReceivedPerSec() const;
    double        bytesSentPerSec() const;
    double        bytesReceivedPerSec() const;

    void setTransportType(TransportType type);
    void setAddress(QString address);
    void setPort(quint16 port);
    void setPacketsPerTest(quint32 count);
    void setSendInterval(quint32 ms);
    void setWaitInterval(quint32 ms);
    void setShouldWait(bool state);
    void setIsLowLatencyMode(bool state);

    Q_INVOKABLE void resetSettings();
    Q_INVOKABLE void startTest();
    Q_INVOKABLE void stopTest();
    Q_INVOKABLE void setAllMessagesEnabled(bool state);

signals:
    void transportTypeChanged();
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
    void speedStatsChanged();

private slots:
    void _onReadyRead();
    void _onSocketDisconnected();
    void _onTransportError(const QString& errorString);
    void _onSendMessageTimeout();
    void _onWaitResponseTimeout();
    void _onMessageEnabledChanged();

private:
    static inline const QString _defaultAddress = "127.0.0.1";
    static inline const quint16 _defaultPort = 9000;
    static inline const quint32 _defaultPacketsPerTest = 1000;
    static inline const quint32 _defaultSendInterval = 50;
    static inline const bool    _defaultIsLowLatencyMode = true;
    static inline const bool    _defaultShouldWaitForResonse = true;
    static inline const quint32 _defaultWaitResponseInterval = 200;
    static inline const quint32 _disconnectInterval = 1000;
    static inline const qint64  _speedWindowMs = 5000;

    QTimer  _sendMessagesTimer;
    QTimer  _waitResponseTimer;
    QTimer  _disconnectTimer;
    QTimer  _statsUpdateTimer;

    QElapsedTimer _testElapsedTimer;

    TransportType _transportType         = TcpTransport;
    QString       _address               = _defaultAddress;
    quint16       _port                  = _defaultPort;
    quint32       _packetsPerTest        = _defaultPacketsPerTest;
    quint32       _sendInterval          = _defaultSendInterval;
    bool          _isLowLatencyMode      = _defaultIsLowLatencyMode;
    bool          _shouldWaitForResponse = _defaultShouldWaitForResonse;
    quint32       _waitResponseInterval  = _defaultWaitResponseInterval;

    quint32 _testPacketsSent       = 0;
    quint32 _testPacketsReceived   = 0;
    qint32  _packetsSent           = 0;
    qint32  _packetsReceived       = 0;
    qint64  _bytesSent             = 0;
    qint64  _bytesReceived         = 0;
    qint32  _packetsLost           = 0;
    qint32  _waitTimeouts          = 0;
    qint32  _packetsLostBySequence = 0;
    double  _elapsedSeconds        = 0.0;

    QVector<TestMessageInfo*> _messages;

    DataLossTransport* _transport            = nullptr;
    QByteArray         _rxBuffer             = {};
    bool               _connected            = false;
    bool               _isWaitingForResponse = false;

    QVariantList       _messagesModel        = {};
    TestMessageInfo*   _expectedInfo         = nullptr;
    quint32            _nextExpectedIdx      = 0;
    quint8             _expectedResponseSeq  = 0;
    bool               _endReconciled        = false;
    uint32_t           _msgTypeIndex         = 0;

    struct SentPacket {
        quint8 seq = 0;
        TestMessageInfo* info = nullptr;
        qint64 sentTimeMs = 0;
    };
    QVector<SentPacket> _sentPackets;

    struct SpeedSample {
        qint64  timeMs          = 0;
        qint32  packetsSent     = 0;
        qint32  packetsReceived = 0;
        qint64  bytesSent       = 0;
        qint64  bytesReceived   = 0;
    };
    QVector<SpeedSample>    _speedHistory  = {};

    DataLossTransport* _createTransport(TransportType type);

    void _saveSettings();
    void _loadSettings();

    void _connectToServer();
    void _disconnectFromServer();

    void _sendNextMessage();
    void _stopSendingMessages();
    void _reconcileSequenceAtEnd();
    void _onStatsUpdateTimeout();

    TestMessageInfo* _nextEnabledMessage();

    static const char* _settingsGroup;
    static const char* _transportTypeKey;
    static const char* _addressKey;
    static const char* _portKey;
    static const char* _packetsPerTestKey;
    static const char* _sendIntervalKey;
    static const char* _isLowLatencyModeKey;
    static const char* _shouldWaitForResponseKey;
    static const char* _waitResponseIntervalKey;
};

#endif // C_DATA_LOSS_TESTER_H

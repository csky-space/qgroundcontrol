#ifndef C_DATA_LOSS_TESTER_H
#define C_DATA_LOSS_TESTER_H

#include <QLoggingCategory>
#include <QObject>
#include <QVariant>
#include <QQmlEngine>
#include <QTimer>
#include <QVector>
#include <QElapsedTimer>
#include <QUrl>

#include "QGCToolbox.h"

#include "DataLossTransport.h"
#include "TestMessageInfo.h"
#include "TestRecord.h"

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

    virtual void setToolbox(QGCToolbox* toolbox);

    // ── Настройки ─────────────────────────────────────────────
    Q_PROPERTY(TransportType transportType       READ transportType       WRITE setTransportType       NOTIFY transportTypeChanged)
    Q_PROPERTY(QString       address             READ address             WRITE setAddress             NOTIFY addressChanged)
    Q_PROPERTY(quint16       port                READ port                WRITE setPort                NOTIFY portChanged)
    Q_PROPERTY(quint32       packetsPerTest      READ packetsPerTest      WRITE setPacketsPerTest      NOTIFY packetsPerTestChanged)
    Q_PROPERTY(quint32       sendInterval        READ sendInterval        WRITE setSendInterval        NOTIFY sendIntervalChanged)
    Q_PROPERTY(quint32       waitInterval        READ waitInterval        WRITE setWaitInterval        NOTIFY waitIntervalChanged)
    Q_PROPERTY(bool          shouldWait          READ shouldWait          WRITE setShouldWait          NOTIFY shouldWaitChanged)
    Q_PROPERTY(bool          isLowLatencyMode    READ isLowLatencyMode    WRITE setIsLowLatencyMode    NOTIFY isLowLatencyModeChanged)

    // ── Состояние ─────────────────────────────────────────────
    Q_PROPERTY(bool          connected             READ connected             NOTIFY connectedChanged)
    Q_PROPERTY(bool          allMessagesEnabled    READ allMessagesEnabled    NOTIFY allMessagesEnabledChanged)
    Q_PROPERTY(QVariantList  messagesModel         READ messagesModel         NOTIFY messagesModelChanged)
    Q_PROPERTY(TestRecord*   activeTest            READ activeTest            NOTIFY activeTestChanged)
    Q_PROPERTY(QVariantList  testHistory           READ testHistory           NOTIFY testHistoryChanged)

    // ── Настройки сообщений ───────────────────────────────────
    Q_PROPERTY(double        zeroFilledPacketChance    READ zeroFilledPacketChance    WRITE setZeroFilledPacketChance    NOTIFY zeroFilledPacketChanceChanged)
    Q_PROPERTY(quint32       ftpPayloadSize            READ ftpPayloadSize            WRITE setFtpPayloadSize            NOTIFY ftpPayloadSizeChanged)


    TransportType transportType() const;
    QString       address() const;
    quint16       port() const;
    quint32       packetsPerTest() const;
    quint32       sendInterval() const;
    quint32       waitInterval() const;
    bool          shouldWait() const;
    bool          isLowLatencyMode() const;

    bool          connected() const;
    bool          allMessagesEnabled() const;
    QVariantList  messagesModel() const;
    TestRecord*   activeTest() const;
    QVariantList  testHistory() const;

    double        zeroFilledPacketChance() const;
    quint32       ftpPayloadSize() const;

    void setTransportType(TransportType type);
    void setAddress(QString address);
    void setPort(quint16 port);
    void setPacketsPerTest(quint32 count);
    void setSendInterval(quint32 ms);
    void setWaitInterval(quint32 ms);
    void setShouldWait(bool state);
    void setIsLowLatencyMode(bool state);
    void setZeroFilledPacketChance(double value);
    void setFtpPayloadSize(quint32 value);

    Q_INVOKABLE void resetSettings();
    Q_INVOKABLE void startTest();
    Q_INVOKABLE void stopTest();
    Q_INVOKABLE void setAllMessagesEnabled(bool state);
    Q_INVOKABLE void setActiveTest(TestRecord* record);
    Q_INVOKABLE void removeTestRecord(TestRecord* record);
    Q_INVOKABLE void clearTestHistory();
    Q_INVOKABLE bool saveActiveLogToFile(const QUrl& fileUrl) const;
    Q_INVOKABLE QString defaultLogFolder() const;
    Q_INVOKABLE static QString getMessageName(quint32 msgid);
    Q_INVOKABLE static QString getCommandName(quint32 commandId);

signals:
    void transportTypeChanged();
    void addressChanged();
    void portChanged();
    void packetsPerTestChanged();
    void sendIntervalChanged();
    void waitIntervalChanged();
    void shouldWaitChanged();
    void isLowLatencyModeChanged();

    void connectedChanged();
    void allMessagesEnabledChanged();
    void messagesModelChanged();

    void activeTestChanged();
    void testHistoryChanged();

    void zeroFilledPacketChanceChanged();
    void ftpPayloadSizeChanged();

private slots:
    void _onReadyRead();
    void _onSocketDisconnected();
    void _onTransportError(const QString& errorString);
    void _onSendMessageTimeout();
    void _onWaitResponseTimeout();
    void _onMessageEnabledChanged();
    void _onStatsUpdateTimeout();

private:
    static inline const QString _defaultAddress = "127.0.0.1";
    static inline const quint16 _defaultPort = 9000;
    static inline const quint32 _defaultPacketsPerTest = 1000;
    static inline const quint32 _defaultSendInterval = 50;
    static inline const bool    _defaultIsLowLatencyMode = true;
    static inline const bool    _defaultShouldWaitForResonse = true;
    static inline const quint32 _defaultWaitResponseInterval = 200;
    static inline const quint32 _disconnectInterval = 1000;

    QTimer        _sendMessagesTimer;
    QTimer        _waitResponseTimer;
    QTimer        _disconnectTimer;
    QTimer        _statsUpdateTimer;
    QElapsedTimer _testElapsedTimer;

    TransportType _transportType         = TcpTransport;
    QString       _address               = _defaultAddress;
    quint16       _port                  = _defaultPort;
    quint32       _packetsPerTest        = _defaultPacketsPerTest;
    quint32       _sendInterval          = _defaultSendInterval;
    bool          _isLowLatencyMode      = _defaultIsLowLatencyMode;
    bool          _shouldWaitForResponse = _defaultShouldWaitForResonse;
    quint32       _waitResponseInterval  = _defaultWaitResponseInterval;

    TestRecord*            _activeTest  = nullptr;
    QVector<TestRecord*>   _testHistory;

    QVector<TestMessageInfo*> _messages;
    QVariantList              _messagesModel;

    DataLossTransport* _transport            = nullptr;
    QByteArray         _rxBuffer;
    bool               _connected            = false;
    bool               _isWaitingForResponse = false;

    quint32 _testPacketsSent       = 0;
    quint32 _expectedStatsId       = 0;
    quint32 _nextExpectedIdx       = 0;
    quint8  _expectedResponseSeq   = 0;
    bool    _endReconciled         = false;
    uint32_t _msgTypeIndex         = 0;

    struct SentPacket {
        quint8  seq        = 0;
        quint32 statsId    = 0;
        qint64  sentTimeMs = 0;
        quint64 payloadHash = 0;
    };
    QVector<SentPacket> _sentPackets;

    double  _zeroFilledPacketChance = 0.5;
    quint32 _ftpPayloadSize = 251;

    DataLossTransport* _createTransport(TransportType type);

    void _saveSettings();
    void _loadSettings();

    void _connectToServer();
    void _disconnectFromServer();

    void _sendNextMessage();
    void _stopSendingMessages();
    void _reconcileSequenceAtEnd();

    TestMessageInfo* _nextEnabledMessage();
    void _beginNewTestRecord();

    static const char* _settingsGroup;
    static const char* _transportTypeKey;
    static const char* _addressKey;
    static const char* _portKey;
    static const char* _packetsPerTestKey;
    static const char* _sendIntervalKey;
    static const char* _isLowLatencyModeKey;
    static const char* _shouldWaitForResponseKey;
    static const char* _waitResponseIntervalKey;

    static quint32 _statsKeyFor(quint32 msgid, quint32 commandId);
    static quint32 _extractCommandId(const mavlink_message_t& msg);
    static quint64 _hashPayload(const mavlink_message_t& msg);
};

#endif // C_DATA_LOSS_TESTER_H

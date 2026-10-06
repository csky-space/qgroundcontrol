#include "DataLossTester.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QSettings>
#include <QQuickWindow>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QHostAddress>
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QEventLoop>
#include <QRandomGenerator>

#include "ScreenToolsController.h"
#include "QGCToolbox.h"
#include "QGCCorePlugin.h"
#include "QGCOptions.h"
#include "Settings/SettingsManager.h"

QGC_LOGGING_CATEGORY(DataLossTesterLog, "DataLossTesterLog")

TestMessageInfo::TestMessageInfo(QString name, std::function<void(mavlink_message_t&)> packCallback):
    _name(name), _packCallback(packCallback) {}

QString TestMessageInfo::name() const {
    return _name;
}

quint32 TestMessageInfo::sent() const {
    return _sent;
}

quint32 TestMessageInfo::received() const {
    return _received;
}

quint32 TestMessageInfo::seqLost() const {
    return _seqLost;
}

quint32 TestMessageInfo::timeoutLost() const {
    return _timeoutLost;
}

double TestMessageInfo::rttAvgMs() const {
    return _rttCount ? (_rttSumMs / _rttCount) : 0.0;
}

double TestMessageInfo::rttP50Ms() const {
    return _rttP50Ms;
}

double TestMessageInfo::rttP95Ms() const {
    return _rttP95Ms;
}

double TestMessageInfo::rttP99Ms() const {
    return _rttP99Ms;
}

double TestMessageInfo::rttMaxMs() const {
    return _rttMaxMs;
}

bool TestMessageInfo::active() const {
    return _active;
}

void TestMessageInfo::setActive(bool state){
    _active = state;
    emit activeChanged();
}

void TestMessageInfo::resetStatictics() {
    _sent        = 0;
    _received    = 0;
    _seqLost     = 0;
    _timeoutLost = 0;
    _rttSumMs    = 0.0;
    _rttCount    = 0;

    _rttSamples.clear();
    _rttPercentilesValid = false;
    _rttP50Ms = _rttP95Ms = _rttP99Ms = _rttMaxMs = 0.0;

    emit sentChanged();
    emit receivedChanged();
    emit seqLostChanged();
    emit timeoutLostChanged();
    emit rttAvgMsChanged();
    emit rttPercentilesChanged();
}

void TestMessageInfo::incrementSent() {
    _sent++;
    emit sentChanged();
}

void TestMessageInfo::incrementReceived() {
    _received++;
    emit receivedChanged();
}

void TestMessageInfo::incrementSeqLost() {
    _seqLost++;
    emit seqLostChanged();
}

void TestMessageInfo::incrementTimeoutLost() {
    _timeoutLost++;
    emit timeoutLostChanged();
}

void TestMessageInfo::addRttSample(double ms) {
    _rttSamples.append(ms);
    _rttSumMs += ms;
    _rttCount++;
    _rttPercentilesValid = false;
    emit rttAvgMsChanged();
}

void TestMessageInfo::packMessage(mavlink_message_t& msg) {
    if(!_packCallback) {
        return;
    }
    _packCallback(msg);
}

static double percentile(const QVector<double>& sorted, double p) {
    if (sorted.isEmpty()) return 0.0;
    if (p <= 0.0) return sorted.first();
    if (p >= 1.0) return sorted.last();

    const double idx  = p * (sorted.size() - 1);
    const int    lo   = int(std::floor(idx));
    const int    hi   = int(std::ceil(idx));
    const double frac = idx - lo;

    if (lo == hi) return sorted[lo];
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

void TestMessageInfo::finalizeRttStatistics() {
    if (_rttPercentilesValid) {
        return;
    }

    if (_rttSamples.isEmpty()) {
        _rttP50Ms = _rttP95Ms = _rttP99Ms = _rttMaxMs = 0.0;
        _rttPercentilesValid = true;
        emit rttPercentilesChanged();
        return;
    }

    QVector<double> sorted = _rttSamples;
    std::sort(sorted.begin(), sorted.end());

    _rttP50Ms = percentile(sorted, 0.50);
    _rttP95Ms = percentile(sorted, 0.95);
    _rttP99Ms = percentile(sorted, 0.99);
    _rttMaxMs = sorted.last();

    _rttPercentilesValid = true;
    emit rttPercentilesChanged();

    qCDebug(DataLossTesterLog)
        << "RTT stats for" << _name
        << "samples=" << sorted.size()
        << "p50=" << _rttP50Ms
        << "p95=" << _rttP95Ms
        << "p99=" << _rttP99Ms
        << "max=" << _rttMaxMs;
}

DataLossTester::DataLossTester(QGCApplication* app, QGCToolbox* toolbox) :
    QGCTool(app, toolbox) {}

DataLossTester::~DataLossTester() {}

void DataLossTester::setToolbox(QGCToolbox *toolbox) {
    QGCTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<DataLossTester>("QGroundControl.dataLossTester", 1, 0, "DataLossTester", "Reference only");

    _sendMessagesTimer.setSingleShot(false);
    _waitResponseTimer.setSingleShot(true);
    _disconnectTimer.setSingleShot(true);

    _sendMessagesTimer.setTimerType(Qt::PreciseTimer);
    _waitResponseTimer.setTimerType(Qt::PreciseTimer);

    connect(&_sendMessagesTimer, &QTimer::timeout, this, &DataLossTester::_onSendMessageTimeout);
    connect(&_waitResponseTimer, &QTimer::timeout, this, &DataLossTester::_onWaitResponseTimeout);
    connect(&_disconnectTimer,   &QTimer::timeout, this, &DataLossTester::_disconnectFromServer);

    auto addMessage = [&](const QString& name, std::function<void(mavlink_message_t&)> pack) {
        auto* info = new TestMessageInfo(name, pack);
        info->setParent(this);
        QQmlEngine::setObjectOwnership(info, QQmlEngine::CppOwnership);

        connect(info, &TestMessageInfo::activeChanged, this, &DataLossTester::_onMessageEnabledChanged);

        _messages.append(info);
        _messagesModel.append(QVariant::fromValue(info));
    };

    static constexpr uint8_t systemId    = 1;
    static constexpr uint8_t componentId = 1;

    addMessage("HEARTBEAT", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_heartbeat_pack(systemId, componentId, &msg,
                MAV_TYPE_GENERIC,
                MAV_AUTOPILOT_GENERIC,
                0,
                0,
                MAV_STATE_UNINIT
            );
        }
        else {
            mavlink_msg_heartbeat_pack(
                systemId, componentId, &msg,
                MAV_TYPE_QUADROTOR,
                MAV_AUTOPILOT_GENERIC,
                MAV_MODE_FLAG_MANUAL_INPUT_ENABLED | MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,
                0x01020304u,
                MAV_STATE_ACTIVE
            );
        }
    });

    addMessage("MAV_CMD_REQUEST_MESSAGE", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                1, 1, MAV_CMD_REQUEST_MESSAGE, 0,
                0, 0, 0, 0, 0, 0, 0
            );
        } else {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                1, 1, MAV_CMD_REQUEST_MESSAGE, 0,
                1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f
            );
        }
    });

    addMessage("MAV_CMD_SET_MESSAGE_INTERVAL ", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                1, 1, MAV_CMD_SET_MESSAGE_INTERVAL, 0,
                0, 0, 0, 0, 0, 0, 0
            );
        } else {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                1, 1, MAV_CMD_SET_MESSAGE_INTERVAL, 0,
                1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f
            );
        }
    });

    addMessage("BATTERY_STATUS", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            uint16_t voltages[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
            uint16_t voltages_ext[4] = {0, 0, 0, 0};
            mavlink_msg_battery_status_pack(
                systemId, componentId, &msg,
                0, MAV_BATTERY_FUNCTION_UNKNOWN, MAV_BATTERY_TYPE_UNKNOWN,
                0, voltages, 0, 0, 0, 0,
                0, MAV_BATTERY_CHARGE_STATE_UNDEFINED,
                voltages_ext, 0, 0
            );
        } else {
            uint16_t voltages[10]    = {12400, 12390, 12410, 12395,
                                        12405, 12398, 12402, 12393,
                                        12407, 12401};
            uint16_t voltages_ext[4] = {12400, 12400, 12400, 12400};
            mavlink_msg_battery_status_pack(
                systemId, componentId, &msg,
                0, MAV_BATTERY_FUNCTION_ALL, MAV_BATTERY_TYPE_LIPO,
                2500, voltages, 1500, 1234, 5678, 87,
                0, MAV_BATTERY_CHARGE_STATE_OK,
                voltages_ext, 0, 0
            );
        }
    });

    addMessage("SYSTEM_TIME", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_system_time_pack(systemId, componentId, &msg, 1234567890123456ULL, 987654321u);
        } else {
            mavlink_msg_system_time_pack(systemId, componentId, &msg, 0, 0);
        }
    });

    addMessage("STATUSTEXT", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            const char text[] = "";
            mavlink_msg_statustext_pack(systemId, componentId, &msg, MAV_SEVERITY_INFO, text, 0, 0);
        } else {
            const char text[] = "DataLossTester payload ABCDEFG 0123456789";
            mavlink_msg_statustext_pack(systemId, componentId, &msg, MAV_SEVERITY_INFO, text, 1, 0);
        }
    });

    addMessage("ATTITUDE", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_attitude_pack(
                systemId, componentId, &msg, 0, 0, 0, 0, 0, 0, 0);
        } else {
            mavlink_msg_attitude_pack(
                systemId, componentId, &msg,
                1000, 0.1f, -0.2f, 1.57f,
                0.01f, -0.02f, 0.5f
            );
        }
    });

    addMessage("VFR_HUD", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_vfr_hud_pack(systemId, componentId, &msg, 0, 0, 0, 0, 0, 0);
        } else {
            mavlink_msg_vfr_hud_pack(systemId, componentId, &msg, 12.5f, 13.7f, 270, 55, 120.5f, 1.2f);
        }
    });

    addMessage("PARAM_VALUE", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            char paramId[16] = "";
            mavlink_msg_param_value_pack(systemId, componentId, &msg, paramId, 0, 0, 0, 0);
        } else {
            char paramId[16] = "TEST_PARAM_1234";
            mavlink_msg_param_value_pack(systemId, componentId, &msg, paramId, 42.42f, MAV_PARAM_TYPE_REAL32, 128, 5);
        }
    });

    addMessage("REQUEST_DATA_STREAM", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_request_data_stream_pack(
                systemId, componentId, &msg,
                0, 0, 0, 0, 0
            );
        } else {
            mavlink_msg_request_data_stream_pack(
                systemId, componentId, &msg,
                1, 1, MAV_DATA_STREAM_ALL, 4, 1
            );
        }
    });

    addMessage("FILE_TRANSFER_PROTOCOL", [](mavlink_message_t& msg) {
        uint8_t payload[251];
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            for (int i = 0; i < 251; ++i) payload[i] = 0;
            mavlink_msg_file_transfer_protocol_pack(
                systemId, componentId, &msg,
                0, 0, 0, payload
            );
        } else {
            for (int i = 0; i < 251; ++i) {
                payload[i] = static_cast<uint8_t>((i * 13 + 7) & 0xFF);
            }
            mavlink_msg_file_transfer_protocol_pack(
                systemId, componentId, &msg,
                0, 1, 1, payload
            );
        }
    });

    addMessage("MAV_CMD_REQUEST_CAMERA_INFORMATION", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                0, 0, MAV_CMD_REQUEST_CAMERA_INFORMATION, 0,
                0, 0, 0, 0, 0, 0, 0
            );
        } else {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                1, 1, MAV_CMD_REQUEST_CAMERA_INFORMATION, 0,
                1.0f, 0, 0, 0, 0, 0, 0
            );
        }
    });

    addMessage("MAV_CMD_REQUEST_CAMERA_SETTINGS", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                0, 0, MAV_CMD_REQUEST_CAMERA_SETTINGS, 0,
                0, 0, 0, 0, 0, 0, 0
            );
        } else {
            mavlink_msg_command_long_pack(
                systemId, componentId, &msg,
                1, 1, MAV_CMD_REQUEST_CAMERA_SETTINGS, 0,
                1.0f, 0, 0, 0, 0, 0, 0
            );
        }
    });

    addMessage("MISSION_REQUEST_LIST", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_mission_request_list_pack(
                systemId, componentId, &msg,
                0, 0, 0
            );
        } else {
            mavlink_msg_mission_request_list_pack(
                systemId, componentId, &msg,
                1, 1, MAV_MISSION_TYPE_MISSION
            );
        }
    });

    addMessage("MISSION_REQUEST_INT", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_mission_request_int_pack(
                systemId, componentId, &msg,
                0, 0, 0, 0
            );
        } else {
            mavlink_msg_mission_request_int_pack(
                systemId, componentId, &msg,
                1, 1, 5, MAV_MISSION_TYPE_MISSION
            );
        }
    });

    addMessage("MISSION_ACK", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_mission_ack_pack(
                systemId, componentId, &msg,
                0, 0, 0, 0
            );
        } else {
            mavlink_msg_mission_ack_pack(
                systemId, componentId, &msg,
                1, 1, MAV_MISSION_ACCEPTED, MAV_MISSION_TYPE_MISSION
            );
        }
    });

    addMessage("PARAM_REQUEST_LIST", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            mavlink_msg_param_request_list_pack(
                systemId, componentId, &msg,
                0, 0
            );
        } else {
            mavlink_msg_param_request_list_pack(
                systemId, componentId, &msg,
                1, 1
            );
        }
    });

    addMessage("PARAM_REQUEST_READ", [](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            char paramId[16] = "";
            mavlink_msg_param_request_read_pack(
                systemId, componentId, &msg,
                0, 0, paramId, 0
            );
        } else {
            char paramId[16] = "SYSID_THISMAV";
            mavlink_msg_param_request_read_pack(
                systemId, componentId, &msg,
                1, 1, paramId, -1
            );
        }
    });

    addMessage("RC_CHANNELS_OVERRIDE ", [](mavlink_message_t& msg) {
        static QRandomGenerator rng(QRandomGenerator::global()->generate());

        mavlink_rc_channels_override_t rc{};

        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            rc.target_system    = 0;
            rc.target_component = 0;

            rc.chan1_raw  = 0;
            rc.chan2_raw  = 0;
            rc.chan3_raw  = 0;
            rc.chan4_raw  = 0;
            rc.chan5_raw  = 0;
            rc.chan6_raw  = 0;
            rc.chan7_raw  = 0;
            rc.chan8_raw  = 0;
            rc.chan9_raw  = 0;
            rc.chan10_raw = 0;
            rc.chan11_raw = 0;
            rc.chan12_raw = 0;
            rc.chan13_raw = 0;
            rc.chan14_raw = 0;
            rc.chan15_raw = 0;
            rc.chan16_raw = 0;
            rc.chan17_raw = 0;
            rc.chan18_raw = 0;
        } else {
            rc.target_system    = 1;
            rc.target_component = 1;

            rc.chan1_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan2_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan3_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan4_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan5_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan6_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan7_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan8_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan9_raw  = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan10_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan11_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan12_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan13_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan14_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan15_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan16_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan17_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
            rc.chan18_raw = static_cast<uint16_t>(rng.bounded(1000, 1100));
        }

        mavlink_msg_rc_channels_override_encode(systemId, componentId, &msg, &rc);
    });

    addMessage("ENCAPSULATED_DATA", [](mavlink_message_t& msg) {
        constexpr uint32_t dataSize = 240;
        uint8_t data[dataSize];
        if (QRandomGenerator::global()->generateDouble() < 0.5) {
            for (int i = 0; i < dataSize; i++) {
                data[i] = 0;
            }
        } else {
            for (int i = 0; i < dataSize; i++) {
                data[i] = static_cast<uint8_t>((i * 7 + 1) & 0xFF);
            }
            if (data[dataSize - 1] == 0) data[dataSize - 1] = 0xA5;
        }
        mavlink_msg_encapsulated_data_pack(systemId, componentId, &msg, 0, data);
    });

    _statsUpdateTimer.setSingleShot(false);
    _statsUpdateTimer.setInterval(200);
    connect(&_statsUpdateTimer, &QTimer::timeout, this, &DataLossTester::_onStatsUpdateTimeout);
}

QString DataLossTester::address() const {
    return _address;
}

quint16 DataLossTester::port() const {
    return _port;
}

quint32 DataLossTester::packetsPerTest() const {
    return _packetsPerTest;
}

quint32 DataLossTester::sendInterval() const {
    return _sendInterval;
}

quint32 DataLossTester::waitInterval() const {
    return _waitResponseInterval;
}

bool DataLossTester::shouldWait() const {
    return _shouldWaitForResponse;
}

bool DataLossTester::isLowLatencyMode() const {
    return _isLowLatencyMode;
}

qint32 DataLossTester::packetsSent() const {
    return _packetsSent;
}

qint32 DataLossTester::packetsReceived() const {
    return _packetsReceived;
}

qint64 DataLossTester::bytesSent() const {
    return _bytesSent;
}

qint64 DataLossTester::bytesReceived() const {
    return _bytesReceived;
}

qint32 DataLossTester::packetsLost() const {
    return _packetsLost;
}

qint32 DataLossTester::waitTimeouts() const {
    return _waitTimeouts;
}

qint32 DataLossTester::packetsLostBySequence() const {
    return _packetsLostBySequence;
}

bool DataLossTester::connected() const {
    return _connected;
}

bool DataLossTester::allMessagesEnabled() const {
    if (_messages.isEmpty()) {
        return false;
    }
    for (const TestMessageInfo* info : _messages) {
        if (!info || !info->active()) {
            return false;
        }
    }
    return true;
}

QVariantList DataLossTester::messagesModel() const {
    return _messagesModel;
}

double DataLossTester::elapsedSeconds() const {
    return _elapsedSeconds;
}

void DataLossTester::setAddress(QString address) {
    if (_address == address) return;
    _address = address;
    emit addressChanged();
}

void DataLossTester::setPort(quint16 port) {
    if (_port == port) return;
    _port = port;
    emit portChanged();
}

void DataLossTester::setPacketsPerTest(quint32 count) {
    if (_packetsPerTest == count) return;
    _packetsPerTest = count;
    emit packetsPerTestChanged();
}

void DataLossTester::setSendInterval(quint32 ms) {
    if (_sendInterval == ms) return;
    _sendInterval = ms;
    emit sendIntervalChanged();
}

void DataLossTester::setWaitInterval(quint32 ms) {
    if (_waitResponseInterval == ms) return;
    _waitResponseInterval = ms;
    emit waitIntervalChanged();
}

void DataLossTester::setShouldWait(bool state) {
    if (_shouldWaitForResponse == state) return;
    _shouldWaitForResponse = state;
    emit shouldWaitChanged();
}

void DataLossTester::setIsLowLatencyMode(bool state) {
    if (_isLowLatencyMode == state) return;
    _isLowLatencyMode = state;
    emit isLowLatencyModeChanged();
}

void DataLossTester::startSendingMessages() {
    if (_connected) {
        qCWarning(DataLossTesterLog) << "Is already sending messages";
        return;
    }

    _connectToServer();
    if (!_connected) return;

    _packetsSent            = 0;
    _packetsReceived        = 0;
    _bytesSent              = 0;
    _bytesReceived          = 0;
    _testPacketsSent        = 0;
    _packetsLost            = 0;
    _waitTimeouts           = 0;
    _packetsLostBySequence  = 0;
    _isWaitingForResponse   = false;
    _expectedResponseSeq    = 0;
    _testPacketsReceived    = 0;
    _endReconciled          = false;
    _msgTypeIndex           = 0;

    _sentPackets.clear();
    _nextExpectedIdx        = 0;

    _elapsedSeconds = 0.0;

    for (TestMessageInfo* info : _messages) {
        info->resetStatictics();
    }
    _expectedInfo = nullptr;

    mavlink_get_channel_status(MAVLINK_COMM_0)->current_tx_seq = 0;

    emit packetsSentChanged();
    emit packetsReceivedChanged();
    emit bytesSentChanged();
    emit bytesReceivedChanged();
    emit packetsLostChanged();
    emit waitTimeoutsChanged();
    emit packetsLostBySequenceChanged();
    emit elapsedSecondsChanged();

    _sendMessagesTimer.setInterval(_sendInterval);
    _waitResponseTimer.setInterval(_waitResponseInterval);
    _disconnectTimer.setInterval(_disconnectInterval);

    _disconnectTimer.stop();
    _sendMessagesTimer.start();

    _testElapsedTimer.start();
    _statsUpdateTimer.start();
}

void DataLossTester::stopSendingMessages() {
    _stopSendingMessages();
    _disconnectFromServer();
}

void DataLossTester::setAllMessagesEnabled(bool enabled) {
    for (TestMessageInfo* info : _messages) {
        if (info) {
            info->setActive(enabled);
        }
    }
}

void DataLossTester::_connectToServer() {
    if (_connected) return;

    if (_address.isEmpty()) {
        qCWarning(DataLossTesterLog) << "Empty address:" << _address;
        return;
    }

    if (!_socket) {
        _socket = new QTcpSocket(this);
        connect(_socket, &QTcpSocket::readyRead,    this, &DataLossTester::_onReadyRead);
        connect(_socket, &QTcpSocket::disconnected, this, &DataLossTester::_onSocketDisconnected);
        connect(_socket, &QTcpSocket::errorOccurred,this, &DataLossTester::_onSocketError);
    }

    _socket->setSocketOption(QAbstractSocket::LowDelayOption, _isLowLatencyMode);

    _socket->connectToHost(_address, _port);
    if (!_socket->waitForConnected(5000)) {
        qCWarning(DataLossTesterLog) << "Failed to connect to" << _address << _port << ":" << _socket->errorString();
        return;
    }

    _rxBuffer.clear();
    mavlink_reset_channel_status(MAVLINK_COMM_0);

    _connected = true;
    emit connectedChanged();

    qCDebug(DataLossTesterLog) << "Connected (bidirectional) to"
                               << _address << _port
                               << "local port =" << _socket->localPort();
}

void DataLossTester::_disconnectFromServer() {
    if (!_socket) return;

    _stopSendingMessages();

    if (!_endReconciled) {
        _reconcileSequenceAtEnd();
        _endReconciled = true;
    }

    _socket->flush();
    _socket->disconnectFromHost();
    if (_socket->state() != QAbstractSocket::UnconnectedState) {
        _socket->waitForDisconnected(2000);
    }
}

void DataLossTester::_onSocketDisconnected() {
    qCDebug(DataLossTesterLog) << "Socket disconnected";
    if (_connected) {
        _connected = false;
        emit connectedChanged();
    }
    _stopSendingMessages();
    _disconnectTimer.stop();
}

void DataLossTester::_onSocketError(QAbstractSocket::SocketError error) {
    Q_UNUSED(error)
    qCWarning(DataLossTesterLog) << "Socket error:" << _socket->errorString();
}

void DataLossTester::_onSendMessageTimeout() {
    if (!_connected) {
        _stopSendingMessages();
        return;
    }
    _sendNextMessage();
}

void DataLossTester::_sendNextMessage() {
    if (!_connected) {
        qCDebug(DataLossTesterLog) << "Failed to send next message — no connection.";
        return;
    }
    if (_messages.isEmpty()) {
        qCDebug(DataLossTesterLog) << "No messages registered.";
        _stopSendingMessages();
        return;
    }

    TestMessageInfo* info = _nextEnabledMessage();
    if (!info) {
        qCDebug(DataLossTesterLog) << "No enabled messages to send. Stopping test.";
        _stopSendingMessages();
        return;
    }

    mavlink_message_t msg{};
    info->packMessage(msg);

    const quint8 sentSeq = msg.seq;

    _sentPackets.append({ sentSeq, info, QDateTime::currentMSecsSinceEpoch() });
    info->incrementSent();

    if (_shouldWaitForResponse) {
        _sendMessagesTimer.stop();
        _expectedResponseSeq  = sentSeq;
        _expectedInfo         = info;
        _isWaitingForResponse = true;
        _waitResponseTimer.start();
    }

    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    const uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);

    const qint64 written = _socket->write(reinterpret_cast<const char*>(buf), len);
    if (written != len) {
        qCWarning(DataLossTesterLog) << "Write size error: written=" << written << "expected=" << len;
    }

    _packetsSent++;
    _testPacketsSent++;
    emit packetsSentChanged();

    _bytesSent += len;
    emit bytesSentChanged();

    if (_testPacketsSent >= _packetsPerTest && !_shouldWaitForResponse) {
        _sendMessagesTimer.stop();
        _disconnectTimer.start();
    }
}

void DataLossTester::_stopSendingMessages() {
    _sendMessagesTimer.stop();
    _waitResponseTimer.stop();
    _isWaitingForResponse = false;

    _statsUpdateTimer.stop();

    if (_testElapsedTimer.isValid()) {
        _elapsedSeconds = _testElapsedTimer.elapsed() / 1000.0;
        emit elapsedSecondsChanged();
    }

    for (TestMessageInfo* info : _messages) {
        if (info) {
            info->finalizeRttStatistics();
        }
    }
}

void DataLossTester::_onWaitResponseTimeout() {
    if (!_isWaitingForResponse) return;

    qCDebug(DataLossTesterLog) << "Wait response timeout for seq" << _expectedResponseSeq;

    _waitTimeouts++;
    emit waitTimeoutsChanged();
    _packetsLost++;
    emit packetsLostChanged();

    if (_expectedInfo) {
        _expectedInfo->incrementTimeoutLost();
    }

    _isWaitingForResponse = false;
    _expectedInfo         = nullptr;

    if (_testPacketsSent >= _packetsPerTest) {
        _disconnectTimer.start();
    } else {
        _sendMessagesTimer.start();
    }
}

void DataLossTester::_onReadyRead() {
    if (!_socket) return;

    const QByteArray chunk = _socket->readAll();
    _rxBuffer.append(chunk);

    if (!chunk.isEmpty()) {
        _bytesReceived += chunk.size();
        emit bytesReceivedChanged();
    }

    mavlink_message_t msg;
    mavlink_status_t  status{};
    qint32 newMessages = 0;
    qint32 lostBySeq   = 0;

    for (int i = 0; i < _rxBuffer.size(); ++i) {
        const uint8_t c = static_cast<uint8_t>(_rxBuffer.at(i));
        if (!mavlink_parse_char(MAVLINK_COMM_0, c, &msg, &status)) {
            continue;
        }
        newMessages++;
        _testPacketsReceived++;

        int found = -1;
        {
            const int logSize = _sentPackets.size();
            const int start   = int(_nextExpectedIdx);
            const int maxLook = qMin(logSize, start + 256);
            for (int k = start; k < maxLook; ++k) {
                if (_sentPackets[k].seq == msg.seq) {
                    found = k;
                    break;
                }
            }
        }

        if (found >= 0) {
            for (int k = int(_nextExpectedIdx); k < found; ++k) {
                if (_sentPackets[k].info) {
                    _sentPackets[k].info->incrementSeqLost();
                }
                lostBySeq++;
            }
            if (_sentPackets[found].info) {
                _sentPackets[found].info->incrementReceived();

                const qint64 rtt = QDateTime::currentMSecsSinceEpoch() - _sentPackets[found].sentTimeMs;
                if (rtt >= 0) {
                    _sentPackets[found].info->addRttSample(double(rtt));
                }
            }
            _nextExpectedIdx = quint32(found + 1);
        }

        if (_isWaitingForResponse && msg.seq == _expectedResponseSeq) {
            _isWaitingForResponse = false;
            _expectedInfo         = nullptr;
            _waitResponseTimer.stop();

            if (_testPacketsSent >= _packetsPerTest) {
                _disconnectTimer.start();
            } else {
                _sendMessagesTimer.start();
            }
        }
    }
    _rxBuffer.clear();

    if (newMessages > 0) {
        _packetsReceived += newMessages;
        emit packetsReceivedChanged();
    }

    if (lostBySeq > 0) {
        _packetsLostBySequence += lostBySeq;
        emit packetsLostBySequenceChanged();
    }

    if (!_shouldWaitForResponse) {
        _disconnectTimer.start();
    }
}

void DataLossTester::_onMessageEnabledChanged() {
    emit allMessagesEnabledChanged();
}

void DataLossTester::_onStatsUpdateTimeout() {
    if (!_testElapsedTimer.isValid()) {
        return;
    }

    _elapsedSeconds = _testElapsedTimer.elapsed() / 1000.0;
    emit elapsedSecondsChanged();
}

void DataLossTester::_reconcileSequenceAtEnd() {
    if (_sentPackets.isEmpty()) return;

    const int remaining = _sentPackets.size() - int(_nextExpectedIdx);
    if (remaining <= 0) return;

    for (int i = int(_nextExpectedIdx); i < _sentPackets.size(); ++i) {
        if (_sentPackets[i].info) {
            _sentPackets[i].info->incrementSeqLost();
        }
    }
    _packetsLostBySequence += remaining;
    emit packetsLostBySequenceChanged();

    qCDebug(DataLossTesterLog)
        << "End-of-test reconciliation: tail loss +" << remaining
        << "(sent =" << _sentPackets.size()
        << ", accounted =" << _nextExpectedIdx << ")";
}

TestMessageInfo* DataLossTester::_nextEnabledMessage() {
    if (_messages.isEmpty()) {
        return nullptr;
    }

    const int count = _messages.size();
    for (int i = 0; i < count; ++i) {
        const int idx = (int(_msgTypeIndex) + i) % count;
        TestMessageInfo* info = _messages[idx];
        if (info && info->active()) {
            _msgTypeIndex = (idx + 1) % count;
            return info;
        }
    }

    return nullptr;
}

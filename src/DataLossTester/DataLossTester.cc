#include "DataLossTester.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QSettings>
#include <QQuickWindow>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QEventLoop>
#include <QRandomGenerator>
#include <QHashFunctions>
#include <QStandardPaths>
#include <QUrl>

#include "ScreenToolsController.h"
#include "QGCToolbox.h"
#include "QGCCorePlugin.h"
#include "QGCOptions.h"
#include "Settings/SettingsManager.h"

QGC_LOGGING_CATEGORY(DataLossTesterLog, "DataLossTesterLog")

const char* DataLossTester::_settingsGroup = "DataLossTester";
const char* DataLossTester::_transportTypeKey = "transportType";
const char* DataLossTester::_addressKey = "address";
const char* DataLossTester::_portKey = "port";
const char* DataLossTester::_packetsPerTestKey = "packetsPerTest";
const char* DataLossTester::_sendIntervalKey = "sendInterval";
const char* DataLossTester::_isLowLatencyModeKey = "isLowLatencyMode";
const char* DataLossTester::_shouldWaitForResponseKey = "shouldWaitForResponse";
const char* DataLossTester::_waitResponseIntervalKey = "waitResponseInterval";

DataLossTester::DataLossTester(QGCApplication* app, QGCToolbox* toolbox) :
    QGCTool(app, toolbox) {
    _activeTest = new TestRecord(this);
}

DataLossTester::~DataLossTester() {}

void DataLossTester::setToolbox(QGCToolbox *toolbox) {
    QGCTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<DataLossTester>("QGroundControl.dataLossTester", 1, 0, "DataLossTester", "Reference only");

    _loadSettings();

    _sendMessagesTimer.setSingleShot(false);
    _waitResponseTimer.setSingleShot(true);
    _disconnectTimer.setSingleShot(true);

    _sendMessagesTimer.setTimerType(Qt::PreciseTimer);
    _waitResponseTimer.setTimerType(Qt::PreciseTimer);

    connect(&_sendMessagesTimer, &QTimer::timeout, this, &DataLossTester::_onSendMessageTimeout);
    connect(&_waitResponseTimer, &QTimer::timeout, this, &DataLossTester::_onWaitResponseTimeout);
    connect(&_disconnectTimer,   &QTimer::timeout, this, &DataLossTester::_disconnectFromServer);

    auto addMessage = [&](const QString& name,
                          quint32 msgid,
                          std::function<void(mavlink_message_t&)> pack,
                          quint32 commandId = 0) {
        auto* info = new TestMessageInfo(name, msgid, pack, commandId);
        info->setParent(this);
        QQmlEngine::setObjectOwnership(info, QQmlEngine::CppOwnership);

        connect(info, &TestMessageInfo::activeChanged, this, &DataLossTester::_onMessageEnabledChanged);

        _messages.append(info);
        _messagesModel.append(QVariant::fromValue(info));
    };

    static constexpr uint8_t systemId    = 1;
    static constexpr uint8_t componentId = 1;

    addMessage("HEARTBEAT", MAVLINK_MSG_ID_HEARTBEAT, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("MAV_CMD_REQUEST_MESSAGE", MAVLINK_MSG_ID_COMMAND_LONG, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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
    }, MAV_CMD_REQUEST_MESSAGE);

    addMessage("MAV_CMD_SET_MESSAGE_INTERVAL ", MAVLINK_MSG_ID_COMMAND_LONG, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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
    }, MAV_CMD_SET_MESSAGE_INTERVAL);

    addMessage("BATTERY_STATUS", MAVLINK_MSG_ID_BATTERY_STATUS, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("SYSTEM_TIME", MAVLINK_MSG_ID_SYSTEM_TIME, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
            mavlink_msg_system_time_pack(systemId, componentId, &msg, 1234567890123456ULL, 987654321u);
        } else {
            mavlink_msg_system_time_pack(systemId, componentId, &msg, 0, 0);
        }
    });

    addMessage("STATUSTEXT", MAVLINK_MSG_ID_STATUSTEXT, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
            const char text[] = "";
            mavlink_msg_statustext_pack(systemId, componentId, &msg, MAV_SEVERITY_INFO, text, 0, 0);
        } else {
            const char text[] = "DataLossTester payload ABCDEFG 0123456789";
            mavlink_msg_statustext_pack(systemId, componentId, &msg, MAV_SEVERITY_INFO, text, 1, 0);
        }
    });

    addMessage("ATTITUDE", MAVLINK_MSG_ID_ATTITUDE, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("VFR_HUD", MAVLINK_MSG_ID_VFR_HUD, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
            mavlink_msg_vfr_hud_pack(systemId, componentId, &msg, 0, 0, 0, 0, 0, 0);
        } else {
            mavlink_msg_vfr_hud_pack(systemId, componentId, &msg, 12.5f, 13.7f, 270, 55, 120.5f, 1.2f);
        }
    });

    addMessage("PARAM_VALUE", MAVLINK_MSG_ID_PARAM_VALUE, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
            char paramId[16] = "";
            mavlink_msg_param_value_pack(systemId, componentId, &msg, paramId, 0, 0, 0, 0);
        } else {
            char paramId[16] = "TEST_PARAM_1234";
            mavlink_msg_param_value_pack(systemId, componentId, &msg, paramId, 42.42f, MAV_PARAM_TYPE_REAL32, 128, 5);
        }
    });

    addMessage("REQUEST_DATA_STREAM", MAVLINK_MSG_ID_REQUEST_DATA_STREAM, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("FILE_TRANSFER_PROTOCOL", MAVLINK_MSG_ID_FILE_TRANSFER_PROTOCOL, [this](mavlink_message_t& msg) {
        uint8_t payload[251];
        for (int i = 0; i < 251; i++) {
            payload[i] = 0;
        }
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
            mavlink_msg_file_transfer_protocol_pack(
                systemId, componentId, &msg,
                0, 0, 0, payload
            );
        } else {
            for (uint32_t i = 0; i < _ftpPayloadSize; i++) {
                payload[i] = static_cast<uint8_t>((i * 13 + 7) & 0xFF);
            }
            mavlink_msg_file_transfer_protocol_pack(
                systemId, componentId, &msg,
                0, 1, 1, payload
            );
        }
    });

    addMessage("MAV_CMD_REQUEST_CAMERA_INFORMATION", MAVLINK_MSG_ID_COMMAND_LONG, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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
    }, MAV_CMD_REQUEST_CAMERA_INFORMATION);

    addMessage("MAV_CMD_REQUEST_CAMERA_SETTINGS", MAVLINK_MSG_ID_COMMAND_LONG, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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
    }, MAV_CMD_REQUEST_CAMERA_SETTINGS);

    addMessage("MISSION_REQUEST_LIST", MAVLINK_MSG_ID_MISSION_REQUEST_LIST, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("MISSION_REQUEST_INT", MAVLINK_MSG_ID_MISSION_REQUEST_INT, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("MISSION_ACK", MAVLINK_MSG_ID_MISSION_ACK, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("PARAM_REQUEST_LIST", MAVLINK_MSG_ID_PARAM_REQUEST_LIST, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("PARAM_REQUEST_READ", MAVLINK_MSG_ID_PARAM_REQUEST_READ, [this](mavlink_message_t& msg) {
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("RC_CHANNELS_OVERRIDE ", MAVLINK_MSG_ID_RC_CHANNELS_OVERRIDE, [this](mavlink_message_t& msg) {
        static QRandomGenerator rng(QRandomGenerator::global()->generate());

        mavlink_rc_channels_override_t rc{};

        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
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

    addMessage("ENCAPSULATED_DATA", MAVLINK_MSG_ID_ENCAPSULATED_DATA, [this](mavlink_message_t& msg) {
        constexpr uint32_t dataSize = 240;
        uint8_t data[dataSize];
        if (QRandomGenerator::global()->generateDouble() < _zeroFilledPacketChance) {
            for (int i = 0; i < dataSize; i++) {
                data[i] = 0;
            }
        } else {
            for (int i = 0; i < dataSize; i++) {
                data[i] = static_cast<uint8_t>((i * 7 + 1) & 0xFF);
            }
            if (data[dataSize - 1] == 0) {
                data[dataSize - 1] = 0xA5;
            }
        }
        mavlink_msg_encapsulated_data_pack(systemId, componentId, &msg, 0, data);
    });

    _statsUpdateTimer.setSingleShot(false);
    _statsUpdateTimer.setInterval(200);
    connect(&_statsUpdateTimer, &QTimer::timeout, this, &DataLossTester::_onStatsUpdateTimeout);
}

DataLossTester::TransportType DataLossTester::transportType() const {
    return _transportType;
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

TestRecord* DataLossTester::activeTest() const {
    return _activeTest;
}

QVariantList DataLossTester::testHistory() const {
    QVariantList list;
    list.reserve(_testHistory.size());
    for (auto* r : _testHistory) {
        list.append(QVariant::fromValue(r));
    }
    return list;
}

double DataLossTester::zeroFilledPacketChance() const {
    return _zeroFilledPacketChance;
}

quint32 DataLossTester::ftpPayloadSize() const {
    return _ftpPayloadSize;
}

void DataLossTester::setTransportType(TransportType type) {
    if (_transportType == type) {
        return;
    }
    _transportType = type;
    emit transportTypeChanged();
    _saveSettings();
}

void DataLossTester::setAddress(QString address) {
    if (_address == address) {
        return;
    }
    _address = address;
    emit addressChanged();
    _saveSettings();
}

void DataLossTester::setPort(quint16 port) {
    if (_port == port) {
        return;
    }
    _port = port;
    emit portChanged();
    _saveSettings();
}

void DataLossTester::setPacketsPerTest(quint32 count) {
    if (_packetsPerTest == count) {
        return;
    }
    _packetsPerTest = count;
    emit packetsPerTestChanged();
    _saveSettings();
}

void DataLossTester::setSendInterval(quint32 ms) {
    if (_sendInterval == ms) {
        return;
    }
    _sendInterval = ms;
    emit sendIntervalChanged();
    _saveSettings();
}

void DataLossTester::setWaitInterval(quint32 ms) {
    if (_waitResponseInterval == ms) {
        return;
    }
    _waitResponseInterval = ms;
    emit waitIntervalChanged();
    _saveSettings();
}

void DataLossTester::setShouldWait(bool state) {
    if (_shouldWaitForResponse == state) {
        return;
    }
    _shouldWaitForResponse = state;
    emit shouldWaitChanged();
    _saveSettings();
}

void DataLossTester::setIsLowLatencyMode(bool state) {
    if (_isLowLatencyMode == state) {
        return;
    }
    _isLowLatencyMode = state;
    emit isLowLatencyModeChanged();
    _saveSettings();
}

void DataLossTester::setZeroFilledPacketChance(double value) {
    if (_zeroFilledPacketChance == value) {
        return;
    }
    _zeroFilledPacketChance = std::clamp(value, 0.0, 1.0);
    emit zeroFilledPacketChanceChanged();
}

void DataLossTester::setFtpPayloadSize(quint32 value) {
    if (_ftpPayloadSize == value) {
        return;
    }
    _ftpPayloadSize = std::clamp(value, 1u, 251u);
    emit ftpPayloadSizeChanged();
}

void DataLossTester::resetSettings() {
    _address               = _defaultAddress;
    _port                  = _defaultPort;
    _packetsPerTest        = _defaultPacketsPerTest;
    _sendInterval          = _defaultSendInterval;
    _isLowLatencyMode      = _defaultIsLowLatencyMode;
    _shouldWaitForResponse = _defaultShouldWaitForResonse;
    _waitResponseInterval  = _defaultWaitResponseInterval;
    _saveSettings();

    qCWarning(DataLossTesterLog) << "settings reset";
}

void DataLossTester::startTest() {
    if (_connected) {
        qCWarning(DataLossTesterLog) << "Is already sending messages";
        return;
    }

    _connectToServer();
    if (!_connected) {
        return;
    }

    _testPacketsSent      = 0;
    _isWaitingForResponse = false;
    _expectedResponseSeq  = 0;
    _expectedStatsId      = 0;
    _endReconciled        = false;
    _msgTypeIndex         = 0;

    _sentPackets.clear();
    _nextExpectedIdx = 0;

    _beginNewTestRecord();

    for (TestMessageInfo* info : _messages) {
        if (info && info->active()) {
            const quint32 key = _statsKeyFor(info->msgid(), info->commandId());
            _activeTest->getOrCreate(key, info->name());
        }
    }

    mavlink_get_channel_status(MAVLINK_COMM_0)->current_tx_seq = 0;

    _sendMessagesTimer.setInterval(_sendInterval);
    _waitResponseTimer.setInterval(_waitResponseInterval);
    _disconnectTimer.setInterval(_disconnectInterval);

    _disconnectTimer.stop();
    _sendMessagesTimer.start();

    _testElapsedTimer.start();
    _statsUpdateTimer.start();
}
void DataLossTester::_beginNewTestRecord() {
    _activeTest = new TestRecord(this);

    const QString transportName = (_transportType == UdpTransport) ? QStringLiteral("UDP") : QStringLiteral("TCP");
    _activeTest->setConfigSnapshot(
        transportName, _address, _port,
        _packetsPerTest, _sendInterval, _waitResponseInterval
    );

    _testHistory.append(_activeTest);

    emit activeTestChanged();
    emit testHistoryChanged();
}

void DataLossTester::stopTest() {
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

void DataLossTester::setActiveTest(TestRecord* record) {
    if (!record) {
        return;
    }
    if (_connected) {
        qCWarning(DataLossTesterLog) << "Cannot switch test record while test is running";
        return;
    }
    if (_activeTest == record) {
        return;
    }
    _activeTest = record;
    emit activeTestChanged();
}

void DataLossTester::removeTestRecord(TestRecord* record) {
    if (!record || _connected) {
        return;
    }

    const int idx = _testHistory.indexOf(record);
    if (idx < 0) {
        return;
    }

    const bool wasActive = (_activeTest == record);
    _testHistory.removeAt(idx);

    if (wasActive) {
        if (_testHistory.isEmpty()) {
            _activeTest = new TestRecord(this);
        } else {
            _activeTest = _testHistory.last();
        }
        emit activeTestChanged();
    }

    emit testHistoryChanged();
    record->deleteLater();
}

void DataLossTester::clearTestHistory() {
    if (_connected) {
        return;
    }

    const bool activeWasInHistory = _testHistory.contains(_activeTest);

    for (auto* r : _testHistory) {
        r->deleteLater();
    }
    _testHistory.clear();

    if (activeWasInHistory || _activeTest == nullptr) {
        _activeTest = new TestRecord(this);
        emit activeTestChanged();
    }

    emit testHistoryChanged();
}

bool DataLossTester::saveActiveLogToFile(const QUrl& fileUrl) const {
    if (!_activeTest) {
        qCWarning(DataLossTesterLog) << "saveActiveLogToFile: no active test";
        return false;
    }
    const QString path = fileUrl.isLocalFile() ? fileUrl.toLocalFile()
                                               : fileUrl.toString();
    if (path.isEmpty()) {
        qCWarning(DataLossTesterLog) << "saveActiveLogToFile: empty path";
        return false;
    }
    return _activeTest->saveLogToFile(path);
}

QString DataLossTester::defaultLogFolder() const {
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QString DataLossTester::getMessageName(quint32 msgid) {
    const mavlink_message_info_t* info = mavlink_get_message_info_by_id(msgid);
    if (info && info->name) {
        return QString::fromLatin1(info->name);
    }
    return QStringLiteral("UNKNOWN(%1)").arg(msgid);
}

void DataLossTester::_connectToServer() {
    if (_connected) {
        return;
    }

    if (_address.isEmpty()) {
        qCWarning(DataLossTesterLog) << "Empty address:" << _address;
        return;
    }

    if (_transport) {
        _transport->disconnect(this);
        _transport->deleteLater();
        _transport = nullptr;
    }

    _transport = _createTransport(_transportType);
    connect(_transport, &DataLossTransport::readyRead,    this, &DataLossTester::_onReadyRead);
    connect(_transport, &DataLossTransport::disconnected, this, &DataLossTester::_onSocketDisconnected);
    connect(_transport, &DataLossTransport::errorOccurred,this, &DataLossTester::_onTransportError);

    _transport->setLowLatency(_isLowLatencyMode);

    if (!_transport->open(_address, _port)) {
        qCWarning(DataLossTesterLog)
            << "Failed to open" << _transport->transportName()
            << "to" << _address << _port << ":" << _transport->errorString();
        _transport->deleteLater();
        _transport = nullptr;
        return;
    }

    _rxBuffer.clear();
    mavlink_reset_channel_status(MAVLINK_COMM_0);

    _connected = true;
    emit connectedChanged();

    qCDebug(DataLossTesterLog) << "Connected (" << _transport->transportName() << ") to"
                               << _address << _port
                               << "local port =" << _transport->localPort();
}

QString DataLossTester::getCommandName(quint32 commandId) {
    switch (commandId) {
    case MAV_CMD_REQUEST_MESSAGE:               return QStringLiteral("MAV_CMD_REQUEST_MESSAGE");
    case MAV_CMD_SET_MESSAGE_INTERVAL:          return QStringLiteral("MAV_CMD_SET_MESSAGE_INTERVAL");
    case MAV_CMD_REQUEST_CAMERA_INFORMATION:    return QStringLiteral("MAV_CMD_REQUEST_CAMERA_INFORMATION");
    case MAV_CMD_REQUEST_CAMERA_SETTINGS:       return QStringLiteral("MAV_CMD_REQUEST_CAMERA_SETTINGS");
    default:
        return QStringLiteral("MAV_CMD(%1)").arg(commandId);
    }
}

void DataLossTester::_disconnectFromServer() {
    if (!_transport) {
        return;
    }

    _stopSendingMessages();

    if (!_endReconciled) {
        _reconcileSequenceAtEnd();
        _endReconciled = true;
    }

    _transport->flush();
    _transport->close();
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

void DataLossTester::_onTransportError(const QString& errorString) {
    qCWarning(DataLossTesterLog) << "Transport error:" << errorString;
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
        _stopSendingMessages();
        return;
    }
    if (_messages.isEmpty()) {
        _stopSendingMessages();
        return;
    }

    TestMessageInfo* info = _nextEnabledMessage();
    if (!info) {
        _stopSendingMessages();
        return;
    }

    mavlink_message_t msg{};
    info->packMessage(msg);

    const quint8  sentSeq = msg.seq;
    const quint32 statsId = _statsKeyFor(msg.msgid, info->commandId());
    const quint64 hash    = _hashPayload(msg);
    const qint64  nowMs   = QDateTime::currentMSecsSinceEpoch();
    const qint64  elapsedMs = _testElapsedTimer.isValid() ? _testElapsedTimer.elapsed() : 0;

    MessageStats* stats = _activeTest->getOrCreate(statsId, info->name());
    stats->incrementSent();

    _sentPackets.append({
        sentSeq,
        statsId,
        QDateTime::currentMSecsSinceEpoch(),
        _hashPayload(msg)
    });

    {
        TestRecord::LogEntry entry;
        entry.wallClockMs = nowMs;
        entry.elapsedMs   = elapsedMs;
        entry.isTx        = true;
        entry.statsId     = statsId;
        entry.msgid       = msg.msgid;
        entry.commandId   = info->commandId();
        entry.seq         = sentSeq;
        entry.payloadSize = msg.len;
        entry.hash        = hash;
        entry.name        = info->name();
        _activeTest->appendLogEntry(std::move(entry));
    }

    if (_shouldWaitForResponse) {
        _sendMessagesTimer.stop();
        _expectedResponseSeq  = sentSeq;
        _expectedStatsId      = statsId;
        _isWaitingForResponse = true;
        _waitResponseTimer.start();
    }

    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    const uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    const QByteArray packet(reinterpret_cast<const char*>(buf), len);

    const qint64 written = _transport->write(packet);
    if (written != len) {
        qCWarning(DataLossTesterLog) << "Write size error: written=" << written << "expected=" << len;
    }

    _activeTest->incrementPacketsSent();
    _activeTest->addBytesSent(len);
    _testPacketsSent++;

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
        _activeTest->setElapsedSeconds(_testElapsedTimer.elapsed() / 1000.0);
    }
    _activeTest->finalizeAll();
}

void DataLossTester::_onWaitResponseTimeout() {
    if (!_isWaitingForResponse) {
        return;
    }

    _activeTest->incrementWaitTimeouts();
    _activeTest->incrementPacketsLost();

    if (MessageStats* s = _activeTest->find(_expectedStatsId)) {
        s->incrementTimeouts();
    }

    _isWaitingForResponse = false;
    _expectedStatsId      = 0;

    if (_testPacketsSent >= _packetsPerTest) {
        _disconnectTimer.start();
    }
    else {
        _sendMessagesTimer.start();
    }
}

void DataLossTester::_onReadyRead() {
    if (!_transport) return;

    const QByteArray chunk = _transport->readAll();
    _rxBuffer.append(chunk);
    if (!chunk.isEmpty()) {
        _activeTest->addBytesReceived(chunk.size());
    }

    mavlink_message_t msg;
    mavlink_status_t  status{};
    qint32 newMessages = 0;
    qint32 lostBySeq   = 0;

    for (int i = 0; i < _rxBuffer.size(); ++i) {
        const uint8_t c = static_cast<uint8_t>(_rxBuffer.at(i));
        if (!mavlink_parse_char(MAVLINK_COMM_0, c, &msg, &status)) continue;

        newMessages++;

        const qint64 nowMs     = QDateTime::currentMSecsSinceEpoch();
        const qint64 elapsedMs = _testElapsedTimer.isValid() ? _testElapsedTimer.elapsed() : 0;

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
                if (MessageStats* s = _activeTest->find(_sentPackets[k].statsId)) {
                    s->incrementSeqLost();
                }
                lostBySeq++;
            }
            if (MessageStats* s = _activeTest->find(_sentPackets[found].statsId)) {
                s->incrementReceived();
                const qint64 rtt = nowMs - _sentPackets[found].sentTimeMs;
                if (rtt >= 0) s->addRttSample(double(rtt));

                const quint64 recvHash = _hashPayload(msg);
                const bool mismatch    = (recvHash != _sentPackets[found].payloadHash);
                if (mismatch) {
                    s->incrementHashMismatch();
                    qCWarning(DataLossTesterLog)
                        << "Payload hash mismatch for" << s->name()
                        << "seq=" << msg.seq;
                }

                TestRecord::LogEntry entry;
                entry.wallClockMs  = nowMs;
                entry.elapsedMs    = elapsedMs;
                entry.isTx         = false;
                entry.statsId      = _sentPackets[found].statsId;
                entry.msgid        = msg.msgid;
                entry.commandId    = _extractCommandId(msg);
                entry.seq          = msg.seq;
                entry.payloadSize  = msg.len;
                entry.hash         = recvHash;
                entry.rttMs        = (rtt >= 0) ? double(rtt) : -1.0;
                entry.hashMismatch = mismatch;
                entry.name         = s->name();
                _activeTest->appendLogEntry(std::move(entry));
            }
            _nextExpectedIdx = quint32(found + 1);
        } else {
            const quint32 cmdId   = _extractCommandId(msg);
            const quint32 statsId = _statsKeyFor(msg.msgid, cmdId);
            const QString name    = cmdId != 0 ? getCommandName(cmdId) : getMessageName(msg.msgid);
            MessageStats* s = _activeTest->getOrCreate(statsId, name);
            s->incrementUnexpected();

            TestRecord::LogEntry entry;
            entry.wallClockMs = nowMs;
            entry.elapsedMs   = elapsedMs;
            entry.isTx        = false;
            entry.statsId     = statsId;
            entry.msgid       = msg.msgid;
            entry.commandId   = cmdId;
            entry.seq         = msg.seq;
            entry.payloadSize = msg.len;
            entry.hash        = _hashPayload(msg);
            entry.unexpected  = true;
            entry.name        = name;
            _activeTest->appendLogEntry(std::move(entry));
        }

        if (_isWaitingForResponse && msg.seq == _expectedResponseSeq) {
            _isWaitingForResponse = false;
            _expectedStatsId  = 0;
            _waitResponseTimer.stop();

            if (_testPacketsSent >= _packetsPerTest) {
                _disconnectTimer.start();
            }
            else {
                _sendMessagesTimer.start();
            }
        }
    }
    _rxBuffer.clear();

    if (newMessages > 0) {
        _activeTest->incrementPacketsReceived(newMessages);
    }
    if (lostBySeq   > 0) {
        _activeTest->incrementPacketsLostBySequence(lostBySeq);
    }

    if (!_shouldWaitForResponse) {
        _disconnectTimer.start();
    }
}

void DataLossTester::_onMessageEnabledChanged() {
    emit allMessagesEnabledChanged();
}

void DataLossTester::_onStatsUpdateTimeout() {
    if (!_testElapsedTimer.isValid()) return;

    const qint64 nowMs = _testElapsedTimer.elapsed();
    _activeTest->setElapsedSeconds(nowMs / 1000.0);
    _activeTest->recordSpeedSample(nowMs);
}

void DataLossTester::_reconcileSequenceAtEnd() {
    if (_sentPackets.isEmpty()) {
        return;
    }

    const int remaining = _sentPackets.size() - int(_nextExpectedIdx);
    if (remaining <= 0) {
        return;
    }

    for (int i = int(_nextExpectedIdx); i < _sentPackets.size(); ++i) {
        if (MessageStats* s = _activeTest->find(_sentPackets[i].statsId)) {
            s->incrementSeqLost();
        }
    }
    _activeTest->incrementPacketsLostBySequence(remaining);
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

DataLossTransport* DataLossTester::_createTransport(TransportType type) {
    switch (type) {
    case UdpTransport: return new UdpDataLossTransport(this);
    case TcpTransport:
    default:           return new TcpDataLossTransport(this);
    }
}

void DataLossTester::_saveSettings() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    settings.setValue(QString(_transportTypeKey), _transportType == UdpTransport ? "udp" : "tcp");
    settings.setValue(QString(_addressKey), _address);
    settings.setValue(QString(_portKey), _port);
    settings.setValue(QString(_packetsPerTestKey), _packetsPerTest);
    settings.setValue(QString(_sendIntervalKey), _sendInterval);
    settings.setValue(QString(_isLowLatencyModeKey), _isLowLatencyMode);
    settings.setValue(QString(_shouldWaitForResponseKey), _shouldWaitForResponse);
    settings.setValue(QString(_waitResponseIntervalKey), _waitResponseInterval);

    qCDebug(DataLossTesterLog) << "settings saved";
}

void DataLossTester::_loadSettings() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    QString transportTypeStr = settings.value(_transportTypeKey, "tcp").toString();
    _transportType = transportTypeStr == "udp" ? UdpTransport : TcpTransport;
    emit transportTypeChanged();

    _address = settings.value(_addressKey, _defaultAddress).toString();;
    emit addressChanged();

    bool ok = false;

    quint16 newPort = static_cast<quint16>(settings.value(_portKey, _defaultPort).toUInt(&ok));
    if (ok) {
        _port = newPort;
        emit portChanged();
    }

    quint32 packetsPerTest = settings.value(_packetsPerTestKey, _defaultPacketsPerTest).toUInt(&ok);
    if (ok) {
        _packetsPerTest = packetsPerTest;
        emit packetsPerTestChanged();
    }

    quint32 sendInterval = settings.value(_sendIntervalKey, _defaultSendInterval).toUInt(&ok);
    if (ok) {
        _sendInterval = sendInterval;
        emit sendIntervalChanged();
    }

    _isLowLatencyMode = settings.value(_isLowLatencyModeKey, _defaultIsLowLatencyMode).toBool();
    emit isLowLatencyModeChanged();

    _shouldWaitForResponse = settings.value(_shouldWaitForResponseKey, _defaultShouldWaitForResonse).toBool();
    emit shouldWaitChanged();

    quint32 waitResponseInterval = settings.value(_waitResponseIntervalKey, _defaultWaitResponseInterval).toUInt(&ok);
    if (ok) {
        _waitResponseInterval = waitResponseInterval;
        emit waitIntervalChanged();
    }

    qCDebug(DataLossTesterLog) << "settings loaded";
}

quint32 DataLossTester::_statsKeyFor(quint32 msgid, quint32 commandId) {
    static constexpr quint32 CmdStatsKeyFlag = 0x80000000u;
    if (commandId != 0) return CmdStatsKeyFlag | (commandId & 0x7FFFFFFFu);
    return msgid;
}

quint32 DataLossTester::_extractCommandId(const mavlink_message_t& msg) {
    if (msg.msgid == MAVLINK_MSG_ID_COMMAND_LONG) {
        mavlink_command_long_t c{};
        mavlink_msg_command_long_decode(&msg, &c);
        return c.command;
    }
    if (msg.msgid == MAVLINK_MSG_ID_COMMAND_INT) {
        mavlink_command_int_t c{};
        mavlink_msg_command_int_decode(&msg, &c);
        return c.command;
    }
    return 0;
}

quint64 DataLossTester::_hashPayload(const mavlink_message_t& msg) {
    return static_cast<quint64>(qHashBits(_MAV_PAYLOAD(&msg), size_t(msg.len)));
}

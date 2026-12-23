#include "JoystickHIDRaw.h"
#include "QGCLoggingCategory.h"

#include <QtCore/QDebug>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QSet>
#include <QtCore/QTextStream>

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

Q_DECLARE_LOGGING_CATEGORY(JoystickLog)

JoystickHIDRaw::JoystickHIDRaw(const QString& name,
                               const QString& devicePath,
                               const HIDDescriptor& descriptor,
                               MultiVehicleManager* multiVehicleManager)
    : Joystick(name,
               descriptor.axisCount(),
               descriptor.buttonCount(),
               descriptor.hatCount(),
               multiVehicleManager)
    , _devicePath(devicePath)
    , _descriptor(descriptor)
{
    _axisValues.resize(qMax(0, descriptor.axisCount()));
    _axisValues.fill(0);
    _hatValues.resize(qMax(0, descriptor.hatCount()));
    _hatValues.fill(0x0F);

    _buildBindings();

    qCDebug(JoystickLog) << QStringLiteral("JoystickHIDRaw [%1] %2").arg(_devicePath, _descriptor.toString());
}

JoystickHIDRaw::~JoystickHIDRaw() {
    if (isRunning()) {
        stop();
    }
}

static QString readHIDName(const QString& hidRawEntry) {
    QFile f(QStringLiteral("/sys/class/hidraw/%1/device/uevent").arg(hidRawEntry));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream ts(&f);
        while (!ts.atEnd()) {
            const QString line = ts.readLine();
            if (line.startsWith(QStringLiteral("HID_NAME="))) {
                return line.mid(9);
            }
        }
    }
    return QStringLiteral("HID Joystick (%1)").arg(hidRawEntry);
}

static bool readDescriptor(const QString& hidRawEntry, QByteArray& outDesc) {
    QFile f(QStringLiteral("/sys/class/hidraw/%1/device/report_descriptor").arg(hidRawEntry));
    if (!f.open(QIODevice::ReadOnly)) return false;
    outDesc = f.readAll();
    return !outDesc.isEmpty();
}

QMap<QString, Joystick*> JoystickHIDRaw::discover(MultiVehicleManager* multiVehicleManager) {
    static QMap<QString, Joystick*> ret;
    QMap<QString, Joystick*> newRet;

    QDir sysDir(QStringLiteral("/sys/class/hidraw"));
    const QStringList entries = sysDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString& entry : entries) {
        QByteArray raw;
        if (!readDescriptor(entry, raw)) continue;

        HIDDescriptor desc;
        if (!desc.parse(raw)) continue;
        if (!desc.looksLikeJoystick()) continue;

        const QString name = readHIDName(entry);
        const QString devicePath = QStringLiteral("/dev/%1").arg(entry);

        QString uniqueName = name + QStringLiteral(" (hidraw)");
        int suffix = 1;
        while (newRet.contains(uniqueName)) {
            uniqueName = QString("%1 %2").arg(name).arg(suffix++);
        }

        if (ret.contains(uniqueName)) {
            newRet[uniqueName] = ret[uniqueName];
            ret.remove(uniqueName);
            qCDebug(JoystickLog) << "Reusing hidraw joystick:" << uniqueName;
        } else {
            newRet[uniqueName] =
                new JoystickHIDRaw(uniqueName, devicePath, desc, multiVehicleManager);
            qCDebug(JoystickLog) << "Discovered hidraw joystick:" << uniqueName << devicePath;
        }
    }

    ret = newRet;
    return ret;
}

void JoystickHIDRaw::_buildBindings() {
    _axisBindings.clear();
    _buttonBindings.clear();
    _hatBindings.clear();

    int axisSlot = 0, buttonSlot = 0, hatSlot = 0;
    for (const auto& r : _descriptor.reports()) {
        for (const auto& f : r.axisFields) {
            if (axisSlot >= _axisCount) break;
            _axisBindings.append({r.reportId, f.bitOffset, f.bitSize, f.logicalMin, f.logicalMax, axisSlot++});
        }
        for (const auto& f : r.buttonFields) {
            if (buttonSlot >= _buttonCount) break;
            _buttonBindings.append({r.reportId, f.bitOffset, f.bitSize, buttonSlot++});
        }
        for (const auto& f : r.hatFields) {
            if (hatSlot >= _hatCount) break;
            _hatBindings.append({r.reportId, f.bitOffset, f.bitSize, hatSlot++});
        }
    }
}

bool JoystickHIDRaw::_open() {
    _fd = ::open(_devicePath.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (_fd < 0) {
        qCWarning(JoystickLog) << "JoystickHidraw: open failed" << _devicePath << "errno=" << errno;
        _removed = true;
        return false;
    }
    _removed = false;
    qCDebug(JoystickLog) << "JoystickHidraw opened" << _devicePath;
    return true;
}

void JoystickHIDRaw::_close() {
    if (_fd >= 0) {
        ::close(_fd);
        _fd = -1;
    }
}

bool JoystickHIDRaw::_update() {
    if (_fd < 0) return false;

    uint8_t buf[kMaxReportLen];
    bool gotData = false;

    for (;;) {
        const ssize_t n = ::read(_fd, buf, sizeof(buf));
        if (n > 0) {
            const int reportIdLen = _descriptor.hasReportIds() ? 1 : 0;
            if (n < reportIdLen) continue;
            const uint8_t rid = reportIdLen ? buf[0] : 0;
            const uint8_t* payload = buf + reportIdLen;
            const int payloadLen = int(n) - reportIdLen;
            _parseReport(rid, payload, payloadLen);
            gotData = true;
            continue;
        }
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            qCWarning(JoystickLog) << "JoystickHIDRaw: read error" << errno;
            _removed = true;
            break;
        }
        _removed = true;
        break;
    }
    return gotData;
}

void JoystickHIDRaw::_parseReport(uint8_t reportId, const uint8_t* payload, int payloadLen) {
    for (const auto& b : _axisBindings) {
        if (b.reportId != reportId) continue;
        if ((b.bitOffset + b.bitSize + 7) / 8 > payloadLen) continue;
        const int raw = _extractBits(payload, b.bitOffset, b.bitSize, b.logicalMin < 0);
        _axisValues[b.slot] = _scaleAxis(raw, b.logicalMin, b.logicalMax);
    }

    for (const auto& b : _buttonBindings) {
        if (b.reportId != reportId) continue;
        if ((b.bitOffset + b.bitSize + 7) / 8 > payloadLen) continue;
        const int v = _extractBits(payload, b.bitOffset, b.bitSize, false);
        if (v) _buttonBits |=  (uint64_t(1) << b.slot);
        else   _buttonBits &= ~(uint64_t(1) << b.slot);
    }

    for (const auto& b : _hatBindings) {
        if (b.reportId != reportId) continue;
        if ((b.bitOffset + b.bitSize + 7) / 8 > payloadLen) continue;
        const int v = _extractBits(payload, b.bitOffset, b.bitSize, false);
        _hatValues[b.slot] = uint8_t(v & 0xFF);
    }
}

int JoystickHIDRaw::_extractBits(const uint8_t* buf, int bitOffset, int bitSize, bool isSigned) {
    if (bitSize <= 0 || bitSize > 32) return 0;
    uint64_t raw = 0;
    for (int i = 0; i < bitSize; ++i) {
        const int b = bitOffset + i;
        const int byteIdx = b / 8;
        const int bitIdx  = b % 8;
        if (buf[byteIdx] & (1u << bitIdx))
            raw |= (uint64_t(1) << i);
    }
    if (isSigned && bitSize < 64) {
        const uint64_t signBit = uint64_t(1) << (bitSize - 1);
        if (raw & signBit) raw |= ~((uint64_t(1) << bitSize) - 1);
    }
    return int(int64_t(raw));
}

int JoystickHIDRaw::_scaleAxis(int raw, int logMin, int logMax) {
    if (logMax <= logMin) return 0;
    const int64_t range = int64_t(logMax) - int64_t(logMin);
    int64_t n = int64_t(raw) - int64_t(logMin);
    if (n < 0) n = 0;
    if (n > range) n = range;
    const int64_t scaled = (n * 65535LL) / range - 32768LL;
    return int(qBound(int64_t(kAxisSlotMin), scaled, int64_t(kAxisSlotMax)));
}

int JoystickHIDRaw::_getAxis(int i) {
    if (i < 0 || i >= _axisValues.size()) return 0;
    return _axisValues[i];
}

bool JoystickHIDRaw::_getButton(int i) {
    if (i < 0 || i >= _buttonCount) return false;
    return ((_buttonBits >> i) & 1u) != 0;
}

bool JoystickHIDRaw::_getHat(int hat, int i) {
    if (hat < 0 || hat >= _hatValues.size()) return false;
    const uint8_t v = _hatValues[hat];
    switch (i) {
    case 0: return v == 0 || v == 1 || v == 7;   // up
    case 1: return v == 3 || v == 4 || v == 5;   // down
    case 2: return v == 5 || v == 6 || v == 7;   // left
    case 3: return v == 1 || v == 2 || v == 3;   // right
    default: return false;
    }
}

bool JoystickHIDRaw::_isUnexpectedlyRemoved() {
    return _removed;
}

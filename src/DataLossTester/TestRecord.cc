#include "TestRecord.h"

TestRecord::TestRecord(QObject* parent)
    : QObject(parent) {}

QVariantList TestRecord::messagesStats() const {
    QVariantList list;
    list.reserve(_ordered.size());
    for (auto* s : _ordered) {
        list.append(QVariant::fromValue(s));
    }
    return list;
}

qint32  TestRecord::packetsSent() const {
    return _packetsSent;
}

qint32  TestRecord::packetsReceived() const {
    return _packetsReceived;
}

qint64  TestRecord::bytesSent() const {
    return _bytesSent;
}

qint64  TestRecord::bytesReceived() const {
    return _bytesReceived;
}

qint32  TestRecord::packetsLost() const {
    return _packetsLost;
}

qint32  TestRecord::waitTimeouts() const {
    return _waitTimeouts;
}

qint32  TestRecord::packetsLostBySequence() const {
    return _packetsLostBySequence;
}

double  TestRecord::elapsedSeconds() const {
    return _elapsedSeconds;
}

quint32 TestRecord::unexpectedTotal() const {
    quint32 total = 0;
    for (auto* s : _ordered) {
        total += s->unexpected();
    }
    return total;
}

double TestRecord::packetsSentPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.packetsSent - a.packetsSent) / dt : 0.0;
}

double TestRecord::packetsReceivedPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.packetsReceived - a.packetsReceived) / dt : 0.0;
}

double TestRecord::bytesSentPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.bytesSent - a.bytesSent) / dt : 0.0;
}

double TestRecord::bytesReceivedPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.bytesReceived - a.bytesReceived) / dt : 0.0;
}

MessageStats* TestRecord::getOrCreate(quint32 msgid, const QString& name) {
    auto it = _byId.find(msgid);
    if (it != _byId.end()) {
        if (!name.isEmpty() && it.value()->name().isEmpty()) {
            it.value()->setName(name);
        }
        return it.value();
    }

    auto* stats = new MessageStats(msgid, this);
    if (!name.isEmpty()) stats->setName(name);

    connect(stats, &MessageStats::unexpectedChanged, this,  &TestRecord::unexpectedTotalChanged);

    _byId.insert(msgid, stats);
    _ordered.append(stats);

    emit messagesStatsChanged();
    return stats;
}

MessageStats* TestRecord::find(quint32 msgid) const {
    auto it = _byId.find(msgid);
    return it != _byId.end() ? it.value() : nullptr;
}

const QVector<MessageStats*>& TestRecord::all() const {
    return _ordered;
}

void TestRecord::incrementPacketsSent() {
    _packetsSent++;
    emit packetsSentChanged();
}

void TestRecord::incrementPacketsReceived(qint32 count) {
    if (count == 0) {
        return;
    }
    _packetsReceived += count;
    emit packetsReceivedChanged();
}

void TestRecord::addBytesSent(qint64 bytes) {
    if (bytes == 0) {
        return;
    }
    _bytesSent += bytes;
    emit bytesSentChanged();
}

void TestRecord::addBytesReceived(qint64 bytes) {
    if (bytes == 0) {
        return;
    }
    _bytesReceived += bytes;
    emit bytesReceivedChanged();
}

void TestRecord::incrementPacketsLost() {
    _packetsLost++;
    emit packetsLostChanged();
}

void TestRecord::incrementWaitTimeouts() {
    _waitTimeouts++;
    emit waitTimeoutsChanged();
}

void TestRecord::incrementPacketsLostBySequence(qint32 count) {
    if (count == 0) {
        return;
    }
    _packetsLostBySequence += count;
    emit packetsLostBySequenceChanged();
}

void TestRecord::setElapsedSeconds(double s) {
    if (qFuzzyCompare(_elapsedSeconds + 1.0, s + 1.0)){
        return;
    }
    _elapsedSeconds = s;
    emit elapsedSecondsChanged();
}

void TestRecord::recordSpeedSample(qint64 timeMs) {
    _speedHistory.append({ timeMs, _packetsSent, _packetsReceived, _bytesSent, _bytesReceived });
    while (_speedHistory.size() > 1 && (timeMs - _speedHistory.first().timeMs) > _speedWindowMs) {
        _speedHistory.removeFirst();
    }
    emit speedStatsChanged();
}

void TestRecord::reset() {
    _packetsSent = 0;
    _packetsReceived = 0;
    _bytesSent = 0;
    _bytesReceived = 0;
    _packetsLost = 0;
    _waitTimeouts = 0;
    _packetsLostBySequence = 0;
    _elapsedSeconds = 0.0;
    _speedHistory.clear();

    for (auto* s : _ordered) {
        s->reset();
    }

    emit packetsSentChanged();
    emit packetsReceivedChanged();
    emit bytesSentChanged();
    emit bytesReceivedChanged();
    emit packetsLostChanged();
    emit waitTimeoutsChanged();
    emit packetsLostBySequenceChanged();
    emit elapsedSecondsChanged();
    emit unexpectedTotalChanged();
    emit speedStatsChanged();
}

void TestRecord::finalizeAll() {
    for (auto* s : _ordered) s->finalizeRttStatistics();
}

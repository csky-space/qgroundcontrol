#include "TestMessageInfo.h"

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

double TestMessageInfo::rttMinMs() const {
    return _rttMinMs;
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
    _rttMinMs = _rttP50Ms = _rttP95Ms = _rttP99Ms = _rttMaxMs = 0.0;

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

    _rttMinMs = sorted.first();
    _rttP50Ms = percentile(sorted, 0.50);
    _rttP95Ms = percentile(sorted, 0.95);
    _rttP99Ms = percentile(sorted, 0.99);
    _rttMaxMs = sorted.last();

    _rttPercentilesValid = true;
    emit rttPercentilesChanged();

    qCDebug(DataLossTesterLog)
        << "RTT stats for" << _name
        << "samples=" << sorted.size()
        << "min=" << _rttMinMs
        << "p50=" << _rttP50Ms
        << "p95=" << _rttP95Ms
        << "p99=" << _rttP99Ms
        << "max=" << _rttMaxMs;
}

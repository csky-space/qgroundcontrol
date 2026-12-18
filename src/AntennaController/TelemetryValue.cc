#include "TelemetryValue.h"

TelemetryValue::TelemetryValue(QString name, QString units, quint32 precision, QObject* parent)
    : QObject(parent), _name(name), _units(units), _precision(precision)
{
    _staleWatchdog.setInterval(_defaultStaleWatchdogInterval);
    _staleWatchdog.setSingleShot(true);
    connect(&_staleWatchdog, &QTimer::timeout, this, &TelemetryValue::_onStaleWatchdogTimeout);
}

void TelemetryValue::reset() {
    _hasValue = false;
    emit hasValueChanged();

    _value = 0.0;
    emit valueChanged();

    setStale(false);
    setErroneous(false);

    _staleWatchdog.stop();
}

void TelemetryValue::setUnits(const QString& units) {
    if (_units == units) {
        return;
    }
    _units = units;
    emit unitsChanged();
}

void TelemetryValue::setPrecision(quint32 precision){
    if (_precision == precision) {
        return;
    }
    _precision = precision;
    emit precisionChanged();
}

void TelemetryValue::setValue(qreal value) {
    _value = value;
    emit valueChanged();

    if (!_hasValue) {
        _hasValue = true;
        emit hasValueChanged();
    }

    if (_isStale) {
        setStale(false);
    }
    _staleWatchdog.start();
}

void TelemetryValue::setStale(bool state) {
    if (_isStale == state) {
        return;
    }
    _isStale = state;
    emit isStaleChanged();
}

void TelemetryValue::setErroneous(bool state) {
    if (_isErroneous == state) {
        return;
    }
    _isErroneous = state;
    emit isErroneousChanged();
}

void TelemetryValue::setStaleTimeout(quint32 ms) {
    _staleWatchdog.setInterval(ms);
}

void TelemetryValue::_onStaleWatchdogTimeout() {
    setStale(true);
}

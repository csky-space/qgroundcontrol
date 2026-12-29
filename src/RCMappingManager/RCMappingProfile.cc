#include "RCMappingProfile.h"

#include <QJsonArray>
#include <QQmlEngine>
#include <QTimer>
#include <QDebug>
#include <cmath>
#include <limits>
#include <algorithm>

#include "Vehicle.h"

static constexpr int kChannelCount = Vehicle::cMaxRcChannels;

// ---------------------------------------------------------------------------

RCMappingProfile::RCMappingProfile(QObject* parent) : QObject(parent) {
    _sourceIndexes     .fill(static_cast<int>(RCMappingSourceType::Unset), kChannelCount);
    _optionIndexes     .fill(-1, kChannelCount);
    _checks            .fill(false, kChannelCount);
    _checkMins         .fill(1000.0f, kChannelCount);
    _checkMaxs         .fill(2000.0f, kChannelCount);
    _calibrationSeconds.fill(0, kChannelCount);

    _initMappers();
    _initCalibrationTimers();
}

RCMappingProfile::~RCMappingProfile() {
    for (auto& v : _mappersModel) delete v.value<RCRangeMapper*>();
    _mappersModel.clear();
    // _calibrationTimers — parented to this, удалятся автоматически
}

void RCMappingProfile::_initMappers() {
    for (int i = 0; i < kChannelCount; i++) {
        auto* m = new RCRangeMapper();
        QQmlEngine::setObjectOwnership(m, QQmlEngine::CppOwnership);
        _mappersModel.append(QVariant::fromValue(m));
    }
}

void RCMappingProfile::_initCalibrationTimers() {
    _calibrationTimers.reserve(kChannelCount);
    for (int i = 0; i < kChannelCount; i++) {
        auto* t = new QTimer(this);
        t->setInterval(1000);
        connect(t, &QTimer::timeout, this, [this, i]() { _onCalibrationTick(i); });
        _calibrationTimers.append(t);
    }
}

RCRangeMapper* RCMappingProfile::mapper(int idx) const {
    if (idx < 0 || idx >= _mappersModel.size()) return nullptr;
    return _mappersModel[idx].value<RCRangeMapper*>();
}

void RCMappingProfile::_notifyModified() {
    if (!_loading && !_builtIn) emit modified();
}

void RCMappingProfile::setBaseName(const QString& n) {
    if (_baseName == n) return;
    _baseName = n;
    emit baseNameChanged();
}

// ---------------------------------------------------------------------------
// Валидность
// ---------------------------------------------------------------------------

bool RCMappingProfile::isMappingValid(int idx) const {
    if (idx < 0 || idx >= _sourceIndexes.size()) return false;
    const int src = _sourceIndexes[idx];
    if (src <= static_cast<int>(RCMappingSourceType::Unset)) return false;
    if (src >= static_cast<int>(RCMappingSourceType::COUNT))  return false;
    if (src >= _optionsCounts.size()) return false;
    const int opt = _optionIndexes[idx];
    return opt >= 0 && opt < _optionsCounts[src];
}

// ---------------------------------------------------------------------------
// Setters
// ---------------------------------------------------------------------------

bool RCMappingProfile::setSourceIndex(int idx, int sourceIndex) {
    if (idx < 0 || idx >= _sourceIndexes.size()) return false;
    if (sourceIndex < 0 || sourceIndex >= static_cast<int>(RCMappingSourceType::COUNT)) return false;
    if (_sourceIndexes[idx] == sourceIndex) return false;

    _sourceIndexes[idx] = sourceIndex;

    const auto st = static_cast<RCMappingSourceType>(sourceIndex);
    if (st == RCMappingSourceType::Fixed)      _optionIndexes[idx] = 0;
    else if (st == RCMappingSourceType::Unset) _optionIndexes[idx] = -1;
    else {
        const int cnt = (sourceIndex < _optionsCounts.size()) ? _optionsCounts[sourceIndex] : 0;
        if (_optionIndexes[idx] < 0 || _optionIndexes[idx] >= cnt)
            _optionIndexes[idx] = cnt > 0 ? 0 : -1;
    }

    // Смена источника инвалидирует калибровку этого канала
    if (_calibrationSeconds[idx] > 0) stopCalibratingMapping(idx);

    emit sourceIndexesChanged();
    emit optionIndexesChanged();
    _updateMappingRanges(idx);
    _notifyModified();
    return true;
}

bool RCMappingProfile::setOptionIndex(int idx, int optionIndex) {
    if (idx < 0 || idx >= _sourceIndexes.size()) return false;
    const int src = _sourceIndexes[idx];
    if (src < 0 || src >= _optionsCounts.size()) return false;
    if (optionIndex < 0 || optionIndex >= _optionsCounts[src]) return false;
    if (_optionIndexes[idx] == optionIndex) return false;

    _optionIndexes[idx] = optionIndex;
    emit optionIndexesChanged();
    _updateMappingRanges(idx);
    _notifyModified();
    return true;
}

bool RCMappingProfile::setInMin(int idx, float v) {
    auto* m = mapper(idx);
    if (!m || m->inMin() == v) return false;
    m->setInMin(v);
    _notifyModified();
    return true;
}

bool RCMappingProfile::setInMax(int idx, float v) {
    auto* m = mapper(idx);
    if (!m || m->inMax() == v) return false;
    m->setInMax(v);
    _notifyModified();
    return true;
}

bool RCMappingProfile::setOutMin(int idx, float v) {
    auto* m = mapper(idx);
    if (!m || m->outMin() == v) return false;
    m->setOutMin(v);
    _notifyModified();
    return true;
}

bool RCMappingProfile::setOutMax(int idx, float v) {
    auto* m = mapper(idx);
    if (!m || m->outMax() == v) return false;
    m->setOutMax(v);
    _notifyModified();
    return true;
}

bool RCMappingProfile::setIsReversed(int idx, bool v) {
    auto* m = mapper(idx); if (!m || m->isReversed() == v) return false;
    m->setIsReversed(v);
    if (_sourceIndexes[idx] == static_cast<int>(RCMappingSourceType::Fixed)) m->remapValue();
    _notifyModified(); return true;
}

bool RCMappingProfile::setIsClamping(int idx, bool v) {
    auto* m = mapper(idx); if (!m || m->IsClamping() == v) return false;
    m->setIsClamping(v);
    if (_sourceIndexes[idx] == static_cast<int>(RCMappingSourceType::Fixed)) m->remapValue();
    _notifyModified(); return true;
}

bool RCMappingProfile::setCheck(int idx, bool v) {
    if (idx < 0 || idx >= _checks.size() || _checks[idx] == v) return false;
    _checks[idx] = v; emit checksChanged(); _notifyModified(); return true;
}

bool RCMappingProfile::setCheckMin(int idx, float v) {
    if (idx < 0 || idx >= _checkMins.size() || _checkMins[idx] == v) return false;
    _checkMins[idx] = v; emit checkMinsChanged(); _notifyModified(); return true;
}

bool RCMappingProfile::setCheckMax(int idx, float v) {
    if (idx < 0 || idx >= _checkMaxs.size() || _checkMaxs[idx] == v) return false;
    _checkMaxs[idx] = v; emit checkMaxsChanged(); _notifyModified(); return true;
}

// ---------------------------------------------------------------------------
// Reset
// ---------------------------------------------------------------------------

void RCMappingProfile::resetMapping(int idx) {
    auto* m = mapper(idx); if (!m) return;
    m->setIsReversed(false);
    m->setIsClamping(true);
    _updateMappingRanges(idx);
    m->resetValue();
    if (_calibrationSeconds[idx] > 0) stopCalibratingMapping(idx);
    _notifyModified();
}

void RCMappingProfile::resetMappingsToDefault() {
    for (int i = 0; i < kChannelCount; i++) {
        if (i < 8) {
            _sourceIndexes[i] = static_cast<int>(RCMappingSourceType::JoystickAxis);
            _optionIndexes[i] = i;
        } else if (i < 20) {
            _sourceIndexes[i] = static_cast<int>(RCMappingSourceType::JoystickButton);
            _optionIndexes[i] = i - 8;
        } else {
            _sourceIndexes[i] = static_cast<int>(RCMappingSourceType::Unset);
            _optionIndexes[i] = -1;
        }
        resetMapping(i);
    }
    emit sourceIndexesChanged();
    emit optionIndexesChanged();
}

void RCMappingProfile::resetChecksToDefault() {
    for (int i = 0; i < kChannelCount; i++) {
        _checks[i] = false; _checkMins[i] = 1000.0f; _checkMaxs[i] = 2000.0f;
    }
    _checks[4] = true; _checkMins[4] = 950; _checkMaxs[4] = 1050;
    _checks[5] = true; _checkMins[5] = 950; _checkMaxs[5] = 1050;
    _checks[7] = true; _checkMins[7] = 950; _checkMaxs[7] = 1050;
    emit checksChanged();
    emit checkMinsChanged();
    emit checkMaxsChanged();
    _notifyModified();
}

// ---------------------------------------------------------------------------
// Ranges
// ---------------------------------------------------------------------------

void RCMappingProfile::_updateMappingRanges(int idx) {
    auto* m = mapper(idx); if (!m) return;

    if (!isMappingValid(idx)) {
        m->setRanges(INT16_MIN, INT16_MAX, 1000, 2000);
        m->resetValue();
        return;
    }

    switch (static_cast<RCMappingSourceType>(_sourceIndexes[idx])) {
    case RCMappingSourceType::JoystickButton:
        m->setRanges(0, 1, 1000, 2000);
        break;
    case RCMappingSourceType::JoystickAxis:
        m->setRanges(INT16_MIN, INT16_MAX, 1000, 2000);
        break;
    case RCMappingSourceType::Fixed:
        m->setRanges(0, 1, 1000, 2000);
        m->setRawValue(0);
        break;
    default:
        m->setRanges(INT16_MIN, INT16_MAX, 1000, 2000);
        m->resetValue();
        return;
    }
}

// ---------------------------------------------------------------------------
// Calibration (один таймер на канал)
// ---------------------------------------------------------------------------

void RCMappingProfile::calibrateMapping(int idx) {
    if (idx < 0 || idx >= kChannelCount || _builtIn) return;

    _calibrationSeconds[idx] = 8;
    emit calibrationSecondsChanged();

    if (auto* m = mapper(idx))
        m->setInRange(std::numeric_limits<float>::infinity(),
                      -std::numeric_limits<float>::infinity());

    _calibrationTimers[idx]->start();
}

void RCMappingProfile::stopCalibratingMapping(int idx) {
    if (idx < 0 || idx >= kChannelCount) return;

    _calibrationTimers[idx]->stop();
    _calibrationSeconds[idx] = 0;

    // Если за время калибровки не пришло ни одного значения — вернуть дефолтные диапазоны
    if (auto* m = mapper(idx)) {
        if (!std::isfinite(m->inMin()) || !std::isfinite(m->inMax()))
            _updateMappingRanges(idx);
    }

    emit calibrationSecondsChanged();
    _notifyModified();
}

void RCMappingProfile::_onCalibrationTick(int idx) {
    if (_calibrationSeconds[idx] > 0) _calibrationSeconds[idx]--;

    if (_calibrationSeconds[idx] == 0) {
        _calibrationTimers[idx]->stop();

        if (auto* m = mapper(idx)) {
            if (!std::isfinite(m->inMin()) || !std::isfinite(m->inMax()))
                _updateMappingRanges(idx);
        }
        _notifyModified();
    }

    emit calibrationSecondsChanged();
}

void RCMappingProfile::stopAllCalibration() {
    bool any = false;
    for (int i = 0; i < kChannelCount; i++) {
        if (_calibrationTimers[i]->isActive()) {
            _calibrationTimers[i]->stop();
            any = true;
        }
        _calibrationSeconds[i] = 0;
    }
    if (any) {
        emit calibrationSecondsChanged();
        _notifyModified();
    }
}

// ---------------------------------------------------------------------------
// Runtime
// ---------------------------------------------------------------------------

float RCMappingProfile::mappedValue(int idx, float def, bool allowInvalidated) const {
    auto* m = mapper(idx);
    if (!m) return def;
    if (m->isValueMapped() || allowInvalidated) return m->mappedValue();
    return def;
}

void RCMappingProfile::setRawValue(int idx, float value) {
    auto* m = mapper(idx); if (!m) return;
    if (_calibrationSeconds[idx] > 0) m->expandInputToFit(value);
    m->setRawValue(value);
}

// ---------------------------------------------------------------------------
// Validation
// ---------------------------------------------------------------------------

QString RCMappingProfile::validationErrorString() const {
    static const std::array<QString, 8> kInputNames = {
        "Ось 0", "Ось 1", "Ось 2", "Ось 3",
        "E",     "B",     "S2",    "C",
    };

    auto nameOf = [this](int ch) -> QString {
        if (!isMappingValid(ch)) return QString("Не назначено");

        const auto src = static_cast<RCMappingSourceType>(_sourceIndexes[ch]);
        const int opt = _optionIndexes[ch];

        int nameIdx = -1;
        if (src == RCMappingSourceType::JoystickAxis)   nameIdx = opt;
        if (src == RCMappingSourceType::JoystickButton) nameIdx = 8 + opt;
        if (nameIdx >= 0 && nameIdx < int(kInputNames.size())) return kInputNames[nameIdx];

        switch (src) {
        case RCMappingSourceType::JoystickAxis:   return QString("Ось %1").arg(opt);
        case RCMappingSourceType::JoystickButton: return QString("Кнопка %1").arg(opt);
        case RCMappingSourceType::Fixed:          return QString("Fixed");
        default:                                  return QString::number(opt);
        }
    };

    QString out;
    for (int i = 0; i < kChannelCount; i++) {
        if (!_checks[i]) continue;
        const float v = mappedValue(i, 1000.0f, true);
        if (v < _checkMins[i] || v > _checkMaxs[i]) {
            out += QString(
                       "RC канал %1 получает данные от элемента управления '%2', "
                       "значение которого '%3' выходит за допустимый диапазон [%4; %5].\n")
                       .arg(i + 1).arg(nameOf(i)).arg(v)
                       .arg(static_cast<qint16>(_checkMins[i]))
                       .arg(static_cast<qint16>(_checkMaxs[i]));
        }
    }
    return out;
}

void RCMappingProfile::generateDefault() {
    _loading = true;
    _name = "Default";
    _baseName.clear();

    for (int i = 0; i < kChannelCount; i++) {
        if (i < 8) {
            _sourceIndexes[i] = static_cast<int>(RCMappingSourceType::JoystickAxis);
            _optionIndexes[i] = i;
        } else if (i < 20) {
            _sourceIndexes[i] = static_cast<int>(RCMappingSourceType::JoystickButton);
            _optionIndexes[i] = i - 8;
        } else {
            _sourceIndexes[i] = static_cast<int>(RCMappingSourceType::Unset);
            _optionIndexes[i] = -1;
        }
        _checks[i]    = false;
        _checkMins[i] = 1000.0f;
        _checkMaxs[i] = 2000.0f;
        _updateMappingRanges(i);
    }
    _checks[4] = true; _checkMins[4] = 950; _checkMaxs[4] = 1050;
    _checks[5] = true; _checkMins[5] = 950; _checkMaxs[5] = 1050;
    _checks[7] = true; _checkMins[7] = 950; _checkMaxs[7] = 1050;

    _loading = false;
    emit nameChanged();
    emit sourceIndexesChanged();
    emit optionIndexesChanged();
    emit checksChanged();
    emit checkMinsChanged();
    emit checkMaxsChanged();
}

QJsonObject RCMappingProfile::toJson() const {
    QJsonObject obj;
    obj["name"] = _name;
    if (!_baseName.isEmpty())     obj["baseName"]          = _baseName;
    if (!_applicableSystems.isEmpty())
        obj["applicableSystems"] = QJsonArray::fromStringList(_applicableSystems);

    QJsonArray arr;
    for (int i = 0; i < kChannelCount; i++) {
        auto* m = mapper(i);
        QJsonObject map;
        map["source"]   = toString(static_cast<RCMappingSourceType>(_sourceIndexes[i]));
        map["option"]   = _optionIndexes[i];
        map["inMin"]    = m->inMin();
        map["inMax"]    = m->inMax();
        map["outMin"]   = m->outMin();
        map["outMax"]   = m->outMax();
        map["reversed"] = m->isReversed();
        map["clamping"] = m->IsClamping();
        map["check"]    = _checks[i];
        map["checkMin"] = _checkMins[i];
        map["checkMax"] = _checkMaxs[i];
        arr.append(map);
    }
    obj["mappings"] = arr;
    return obj;
}

bool RCMappingProfile::loadFromJson(const QJsonObject& obj) {
    const QString n = obj["name"].toString();
    if (n.isEmpty() || !obj.contains("mappings")) return false;

    _loading = true;

    _name     = n;
    _baseName = obj["baseName"].toString();

    _applicableSystems.clear();
    for (const auto& v : obj["applicableSystems"].toArray())
        _applicableSystems.append(v.toString());

    const QJsonArray arr = obj["mappings"].toArray();
    if (arr.size() < kChannelCount) { _loading = false; return false; }

    for (int i = 0; i < kChannelCount; i++) {
        const QJsonObject map = arr[i].toObject();
        _sourceIndexes[i] = static_cast<int>(fromString(map["source"].toString()));
        _optionIndexes[i] = map["option"].toInt(-1);

        auto* m = mapper(i);
        m->setRanges(
            map["inMin"].toDouble(0.0),
            map["inMax"].toDouble(1.0),
            map["outMin"].toDouble(1000.0),
            map["outMax"].toDouble(2000.0));
        m->setIsReversed(map["reversed"].toBool(false));
        m->setIsClamping(map["clamping"].toBool(true));

        _checks[i]    = map["check"].toBool(false);
        _checkMins[i] = map["checkMin"].toDouble(1000.0);
        _checkMaxs[i] = map["checkMax"].toDouble(2000.0);
    }

    _loading = false;

    emit nameChanged();
    emit baseNameChanged();
    emit sourceIndexesChanged();
    emit optionIndexesChanged();
    emit checksChanged();
    emit checkMinsChanged();
    emit checkMaxsChanged();
    return true;
}
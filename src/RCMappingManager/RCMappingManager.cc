
#include "RCMappingManager.h"
#include "RCMappingSourceType.h"
#include "QGCApplication.h"

#include <QQmlEngine>

#include "Vehicle.h"
#include "ServoController/ServoController.h"
#include "Joystick.h"

Q_LOGGING_CATEGORY(RCMappingManagerLog, "RCMappingManagerLog")

RCMappingManager::RCMappingManager(Joystick* joystick)
    : _joystick(joystick)
    , _sourceIndexes(cMaxRcChannels)
    , _optionIndexes(cMaxRcChannels) {
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

RCMappingManager::~RCMappingManager() {
    for (int32_t i = 0; i < _mappersModel.size(); i++) {
        RCRangeMapper* mapper = _mappersModel[i].value<RCRangeMapper*>();
        mapper->deleteLater();
    }
    for (int32_t i = 0; i < _calibrationTimers.size(); i++) {
        _calibrationTimers[i]->deleteLater();
    }
}

void RCMappingManager::init() {
    // initialize flags
    for (int32_t i = 0; i < RCMappingManager::cMaxRcChannels; i++) {
        _manualSetFlags.push_back(false);
    }

    // Initialize sources
    int32_t sourcesCount = static_cast<int32_t>(RCMappingSourceType::COUNT);
    for (int32_t sourceIndex = 0; sourceIndex < sourcesCount; sourceIndex++) {
        _sourcesList.push_back(toString(static_cast<RCMappingSourceType>(sourceIndex)));
    }
    _sourcesList.push_back("Unset");

    // Initialize options
    _optionsList.resize(sourcesCount + 1);
    for (int32_t axisIndex = 0; axisIndex < _joystick->axisCount(); axisIndex++) {
        _optionsList[static_cast<int32_t>(RCMappingSourceType::JoystickAxis)].push_back(QString("Axis") + QString::number(axisIndex));
    }
    for (int32_t buttonIndex = 0; buttonIndex < _joystick->totalButtonCount(); buttonIndex++) {
        _optionsList[static_cast<int32_t>(RCMappingSourceType::JoystickButton)].push_back(QString("Button") + QString::number(buttonIndex));
    }

    // initialize mappers
    for (int32_t i = 0; i < RCMappingManager::cMaxRcChannels; i++) {
        RCRangeMapper* mapper = new RCRangeMapper();
        QQmlEngine::setObjectOwnership(mapper, QQmlEngine::CppOwnership);
        _mappersModel.append(QVariant::fromValue(mapper));
    }

    // init calibration timers
    for (int32_t i = 0; i < RCMappingManager::cMaxRcChannels; i++) {
        _calibrationSeconds.push_back(0);
        _calibrationTimers.push_back(new QTimer());
        _calibrationTimers[i]->setInterval(1000);
        connect(_calibrationTimers[i], &QTimer::timeout, [this, i]() {
            if (_calibrationSeconds[i] > 0) {
                _calibrationSeconds[i] -= 1;
            }
            if(_calibrationSeconds[i] == 0) {
                _calibrationTimers[i]->stop();
                _saveSettings();
            }
            emit this->calibrationSecondsChanged();
        });
    }

    emit sourcesListChanged();
    emit optionsListChanged();
    emit mappersModelChanged();

    resetToDefault(false);

    _loadSettings();

    connect(_joystick, &Joystick::axisValuesPolled, this, &RCMappingManager::onAxisValuesPolled);
    connect(_joystick, &Joystick::buttonValuesPolled, this, &RCMappingManager::onButtonValuesPolled);
}

float RCMappingManager::getMappedValue(int mappingIndex, float defaultValue, bool allowInvalidated) {
    if (mappingIndex < 0 || mappingIndex >= _mappersModel.size()) {
        qCWarning(RCMappingManagerLog) << "getMappingValue: Mapping index out of range:" << mappingIndex;
        return defaultValue;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();

    if (mapper->isValueMapped() || allowInvalidated) {
        return mapper->mappedValue();
    }

    return defaultValue;
}

void RCMappingManager::setAdvancedMode(bool state) {
    _isAdvancedMode = state;
    emit isAdvancedModeChanged();
}

void RCMappingManager::setSourceIndex(int mappingIndex, int sourceIndex) {
    if (mappingIndex < 0 || mappingIndex >= _mappersModel.size()) {
        qCWarning(RCMappingManagerLog) << "setSourceIndex: Mapping index out of range:" << mappingIndex;
        return;
    }

    if (sourceIndex < 0 || sourceIndex >= _sourcesList.size()) {
        qCWarning(RCMappingManagerLog) << "setSourceIndex: Source index out of range:" << sourceIndex;
        return;
    }

    _sourceIndexes[mappingIndex] = sourceIndex;

    emit sourceIndexesChanged();
    emit optionIndexesChanged();

    _updateMapping(mappingIndex);
}

void RCMappingManager::setOptionIndex(int mappingIndex, int optionIndex) {
    if (mappingIndex < 0 || mappingIndex >= _mappersModel.size()) {
        qCWarning(RCMappingManagerLog) << "setOptionIndex: Mapping index out of range:" << mappingIndex;
        return;
    }

    if (optionIndex < 0 || optionIndex >= _optionsList[_sourceIndexes[mappingIndex]].size()) {
        qCWarning(RCMappingManagerLog) << "setOptionIndex: Option index out of range:" << optionIndex;
        return;
    }

    _optionIndexes[mappingIndex] = optionIndex;

    emit optionIndexesChanged();

    _updateMapping(mappingIndex);
}

void RCMappingManager::setManualSetFlag(int mappingIndex, bool state) {
    if (mappingIndex < 0 || mappingIndex >= _mappersModel.size()) {
        qCWarning(RCMappingManagerLog) << "setManualSetFlag: Mapping index out of range:" << mappingIndex;
        return;
    }

    _manualSetFlags[mappingIndex] = state;

    emit manualSetFlagsChanged();

    if (!state) {
        resetMapping(mappingIndex);
    } else {
        _saveSettings();
    }
}

void RCMappingManager::resetToDefault(bool save) {
    resetChecksToDefault(false);
    resetMappingsToDefault(false);
    if (save) {
        _saveSettings();
    }
}

void RCMappingManager::resetMappingsToDefault(bool save) {
    for (int32_t mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        if (mappingIndex < 8) {
            _sourceIndexes[mappingIndex] = static_cast<int32_t>(RCMappingSourceType::JoystickAxis);
            _optionIndexes[mappingIndex] = mappingIndex;
        }
        else if (mappingIndex < 16) {
            _sourceIndexes[mappingIndex] = static_cast<int32_t>(RCMappingSourceType::JoystickButton);
            _optionIndexes[mappingIndex] = mappingIndex - 8;
        }
        else {
            _sourceIndexes[mappingIndex] = static_cast<int32_t>(RCMappingSourceType::COUNT);
            _optionIndexes[mappingIndex] = -1;
        }
        resetMapping(mappingIndex, false);
    }

    emit sourceIndexesChanged();
    emit optionIndexesChanged();

    if (save) {
        _saveSettings();
    }
}

void RCMappingManager::resetChecksToDefault(bool save) {
    _checks.resize(cMaxRcChannels);
    _checkMins.resize(cMaxRcChannels);
    _checkMaxs.resize(cMaxRcChannels);

    for (int32_t mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        _checks[mappingIndex] = false;
        _checkMins[mappingIndex] = 1000;
        _checkMaxs[mappingIndex] = 2000;
    }

    _checks[4] = true;
    _checkMins[4] = 950;
    _checkMaxs[4] = 1050;
    _checks[5] = true;
    _checkMins[5] = 950;
    _checkMaxs[5] = 1050;
    _checks[7] = true;
    _checkMins[7] = 950;
    _checkMaxs[7] = 1050;

    emit checksChanged();
    emit checkMinsChanged();
    emit checkMaxsChanged();

    if (save) {
        _saveSettings();
    }
}

void RCMappingManager::_saveSettings() {
    QSettings settings;

    settings.beginGroup(_settingsGroup);
    settings.setValue(QString(_isAdvancedModeKey), _isAdvancedMode);

    for (int mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        settings.setValue(QString(_sourceIndexKey).arg(mappingIndex), _sourceIndexes[mappingIndex]);
        settings.setValue(QString(_optionIndexKey).arg(mappingIndex), _optionIndexes[mappingIndex]);
        settings.setValue(QString(_manualSetFlagKey).arg(mappingIndex), _manualSetFlags[mappingIndex]);
    }

    for (int mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
        settings.setValue(QString(_inMinKey).arg(mappingIndex), mapper->inMin());
        settings.setValue(QString(_inMaxKey).arg(mappingIndex), mapper->inMax());
        settings.setValue(QString(_outMinKey).arg(mappingIndex), mapper->outMin());
        settings.setValue(QString(_outMaxKey).arg(mappingIndex), mapper->outMax());
        settings.setValue(QString(_isReversedKey).arg(mappingIndex), mapper->isReversed());
        settings.setValue(QString(_isClampingKey).arg(mappingIndex), mapper->IsClamping());

        settings.setValue(QString(_isCheckKey).arg(mappingIndex), _checks[mappingIndex]);
        settings.setValue(QString(_isCheckMinKey).arg(mappingIndex), _checkMins[mappingIndex]);
        settings.setValue(QString(_isCheckMaxKey).arg(mappingIndex), _checkMaxs[mappingIndex]);
    }
}

void RCMappingManager::_loadSettings() {
    QSettings settings;

    _isAdvancedMode = settings.value(QString(_isAdvancedModeKey), false).toBool();
    emit isAdvancedModeChanged();

    for (int mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        _sourceIndexes[mappingIndex] = settings.value(QString(_sourceIndexKey).arg(mappingIndex), _sourceIndexes[mappingIndex]).toInt();
        _optionIndexes[mappingIndex] = settings.value(QString(_optionIndexKey).arg(mappingIndex), _optionIndexes[mappingIndex]).toInt();
        _manualSetFlags[mappingIndex] = settings.value(QString(_manualSetFlagKey).arg(mappingIndex), _manualSetFlags[mappingIndex]).toBool();
    }

    for (int mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
        float inMin = settings.value(QString(_inMinKey).arg(mappingIndex), mapper->inMin()).toFloat();
        float inMax = settings.value(QString(_inMaxKey).arg(mappingIndex), mapper->inMax()).toFloat();
        float outMin = settings.value(QString(_outMinKey).arg(mappingIndex), mapper->outMin()).toFloat();
        float outMax = settings.value(QString(_outMaxKey).arg(mappingIndex), mapper->outMax()).toFloat();
        mapper->setRanges(inMin, inMax, outMin, outMax);

        bool isReversed = settings.value(QString(_isReversedKey).arg(mappingIndex), mapper->isReversed()).toBool();
        mapper->setIsReversed(isReversed);

        bool IsClamping = settings.value(QString(_isClampingKey).arg(mappingIndex), mapper->IsClamping()).toBool();
        mapper->setIsClamping(IsClamping);

        _checks[mappingIndex] = settings.value(QString(_isCheckKey).arg(mappingIndex), _checks[mappingIndex]).toBool();
        _checkMins[mappingIndex] = settings.value(QString(_isCheckMinKey).arg(mappingIndex), _checkMins[mappingIndex]).toFloat();
        _checkMaxs[mappingIndex] = settings.value(QString(_isCheckMaxKey).arg(mappingIndex), _checkMaxs[mappingIndex]).toFloat();
    }

    _updateMappings();
}

void RCMappingManager::_updateMappings() {
    for (int32_t mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        _updateMapping(mappingIndex);
    }
}

void RCMappingManager::_updateMapping(int32_t mappingIndex) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "_updateMapping: Mapping index out of range:" << mappingIndex;
        return;
    }

    if (_manualSetFlags[mappingIndex]) {
        _updateMappingRanges(mappingIndex);
    }
    else {
        resetMapping(mappingIndex);
    }
}

void RCMappingManager::_updateMappingRanges(int32_t mappingIndex) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "_updateMappingRanges: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();

    if (!_isMappingValid(mappingIndex)) {
        mapper->setRanges(INT16_MIN, INT16_MAX, 1000, 2000);
        mapper->resetValue();
    }
    else {
        switch(static_cast<RCMappingSourceType>(_sourceIndexes[mappingIndex])) {
            case RCMappingSourceType::JoystickButton: {
                mapper->setRanges(0, 1, 1000, 2000);
                break;
            }
            case RCMappingSourceType::JoystickAxis: {
                mapper->setRanges(INT16_MIN, INT16_MAX, 1000, 2000);
                break;
            }
            default:
                mapper->setRanges(INT16_MIN, INT16_MAX, 1000, 2000);
                mapper->resetValue();
                return;
        }
    }

    _saveSettings();
}

void RCMappingManager::calibrateMapping(int mappingIndex) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "calibrateMapping: Mapping index out of range:" << mappingIndex;
        return;
    }

    _calibrationSeconds[mappingIndex] = 8;
    emit calibrationSecondsChanged();

    _manualSetFlags[mappingIndex] = true;
    emit manualSetFlagsChanged();

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setInRange(std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity());

    _calibrationTimers[mappingIndex]->start();
}

void RCMappingManager::stopCalibratingMapping(int mappingIndex) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "stopCalibratingMapping: Mapping index out of range:" << mappingIndex;
        return;
    }

    _calibrationTimers[mappingIndex]->stop();

    _calibrationSeconds[mappingIndex] = 0;
    emit calibrationSecondsChanged();

    _saveSettings();
}

void RCMappingManager::setInMin(int mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setInMin: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setInMin(value);

    _saveSettings();
}

void RCMappingManager::setInMax(int mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setInMax: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setInMax(value);

    _saveSettings();
}

void RCMappingManager::setOutMin(int mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setOutMin: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setOutMin(value);

    _saveSettings();
}

void RCMappingManager::setOutMax(int mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setOutMax: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setOutMax(value);

    _saveSettings();
}

void RCMappingManager::setIsReversed(int mappingIndex, bool state) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setIsReversed: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setIsReversed(state);

    _saveSettings();
}

void RCMappingManager::setIsClamping(int mappingIndex, bool state) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setIsClamping: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setIsClamping(state);

    _saveSettings();
}

void RCMappingManager::setCheck(int mappingIndex, bool state) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setCheck: Mapping index out of range:" << mappingIndex;
        return;
    }

    if (_checks[mappingIndex] == state) {
        return;
    }

    _checks[mappingIndex] = state;
    emit checksChanged();

    _saveSettings();
}

void RCMappingManager::setCheckMin(int mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setCheckMin: Mapping index out of range:" << mappingIndex;
        return;
    }

    _checkMins[mappingIndex] = value;
    emit checkMinsChanged();

    _saveSettings();
}

void RCMappingManager::setCheckMax(int mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "setCheckMax: Mapping index out of range:" << mappingIndex;
        return;
    }

    _checkMaxs[mappingIndex] = value;
    emit checkMaxsChanged();

    _saveSettings();
}

QString RCMappingManager::getValidationErrorString() {
    auto getInputName = [this](qint32 channelIndex) -> QString {
        static const std::array<QString, 8> inputNames = {
            "Ось 0", "Ось 1", "Ось 2", "Ось 3",
            "E",     "B",     "S2",    "C",
        };

        if (!_isMappingValid(channelIndex)) {
            return QString("Не назначено");
        }

        const auto sourceType = static_cast<RCMappingSourceType>(_sourceIndexes[channelIndex]);
        const qint32 optionIndex = _optionIndexes[channelIndex];

        qint32 nameIndex = -1;
        switch (sourceType) {
        case RCMappingSourceType::JoystickAxis:
            nameIndex = optionIndex;
            break;
        case RCMappingSourceType::JoystickButton:
            nameIndex = 8 + optionIndex;
            break;
        default:
            break;
        }

        if (nameIndex >= 0 && nameIndex < static_cast<qint32>(inputNames.size())) {
            return inputNames[nameIndex];
        }

        switch (sourceType) {
        case RCMappingSourceType::JoystickAxis:
            return QString("Ось %1").arg(optionIndex);
        case RCMappingSourceType::JoystickButton:
            return QString("Кнопка %1").arg(optionIndex);
        default:
            return QString::number(optionIndex);
        }
    };

    QString str;
    for (qint32 i = 0; i < cMaxRcChannels; i++) {
        if (!_checks[i]) {
            continue;
        }

        const float value = getMappedValue(i);
        if (value < _checkMins[i] || value > _checkMaxs[i]) {
            const QString name = getInputName(i);

            const QString line = QString(
                                     "RC канал %1 получает данные от элемента управления '%2', "
                                     "значение которого '%3' выходит за допустимый диапазон [%4; %5].\n")
                                     .arg(i + 1)
                                     .arg(name)
                                     .arg(value)
                                     .arg(static_cast<qint16>(_checkMins[i]))
                                     .arg(static_cast<qint16>(_checkMaxs[i]));

            str += line;
        }
    }
    return str;
}

void RCMappingManager::resetMapping(int mappingIndex, bool save) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "resetMapping: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->setIsReversed(false);
    mapper->setIsClamping(true);

    _updateMappingRanges(mappingIndex);

    mapper->resetValue();

    _manualSetFlags[mappingIndex] = false;
    emit manualSetFlagsChanged();

    _calibrationTimers[mappingIndex]->stop();
    _calibrationSeconds[mappingIndex] = 0;
    emit calibrationSecondsChanged();

    if (save) {
        _saveSettings();
    }
}

void RCMappingManager::_updateMappedValue(int32_t mappingIndex) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "_updateMappedValue: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();
    mapper->remapValue();
}

bool RCMappingManager::_isMappingValid(int32_t mappingIndex) {
    return (
        mappingIndex >= 0 &&
        mappingIndex < cMaxRcChannels &&
        _sourceIndexes[mappingIndex] >= 0 &&
        _sourceIndexes[mappingIndex] < static_cast<int32_t>(RCMappingSourceType::COUNT) &&
        _optionIndexes[mappingIndex] >= 0 &&
        _optionIndexes[mappingIndex] < _optionsList[_sourceIndexes[mappingIndex]].size()
    ); 
}

void RCMappingManager::_setMappingRawValue(int32_t mappingIndex, float value) {
    if (mappingIndex < 0 || mappingIndex >= cMaxRcChannels) {
        qCWarning(RCMappingManagerLog) << "_setMappingRawValue: Mapping index out of range:" << mappingIndex;
        return;
    }

    RCRangeMapper* mapper = _mappersModel[mappingIndex].value<RCRangeMapper*>();

    if (_calibrationSeconds[mappingIndex] > 0) {
        mapper->expandInputToFit(value);
    }
    
    mapper->setRawValue(value);
}

void RCMappingManager::onAxisValuesPolled(QVector<int> values) {
    for (int mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        if (_sourceIndexes[mappingIndex] != static_cast<int32_t>(RCMappingSourceType::JoystickAxis)) continue;
        int optionIndex = _optionIndexes[mappingIndex];
        if (optionIndex < 0 || optionIndex >= values.size()) continue;
        _setMappingRawValue(mappingIndex, static_cast<float>(values[optionIndex]));
    }
}

void RCMappingManager::onButtonValuesPolled(QVector<int> values) {
    for (int mappingIndex = 0; mappingIndex < cMaxRcChannels; mappingIndex++) {
        if (_sourceIndexes[mappingIndex] != static_cast<int32_t>(RCMappingSourceType::JoystickButton)) continue;
        int optionIndex = _optionIndexes[mappingIndex];
        if (optionIndex < 0 || optionIndex >= values.size()) continue;
        _setMappingRawValue(mappingIndex, static_cast<float>(values[optionIndex]));
    }
}

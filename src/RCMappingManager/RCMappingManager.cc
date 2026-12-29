#include "RCMappingManager.h"
#include "RCMappingProfile.h"
#include "RCMappingSourceType.h"
#include "QGCApplication.h"

#include <QQmlEngine>
#include <QSettings>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
#include <QtGlobal>

#include <array>

#include "Joystick.h"
#include "ServoController/ServoController.h"

Q_LOGGING_CATEGORY(RCMappingManagerLog, "RCMappingManagerLog")

RCMappingManager::RCMappingManager(Joystick* joystick)
    : _joystick(joystick) {
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
}

RCMappingManager::~RCMappingManager() {
    for (auto* p : _profiles) { p->setParent(nullptr); delete p; }
}

void RCMappingManager::init() {
#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
    setCurrentSystemId("linux");
#elif defined(Q_OS_ANDROID)
    setCurrentSystemId("android");
#elif defined(Q_OS_WIN)
    setCurrentSystemId("windows");
#endif

    _initSourcesAndOptions();
    _loadBuiltInProfiles();
    _loadUserProfiles();
    _loadManagerSettings();

    if (!_activeProfile) {
        RCMappingProfile* def = _findProfile("Radiomaster TX12 for Venik (Linux)");
        if (!def) {
            def = _findProfile("Default");
        }
        if (!def && !_profiles.isEmpty()) def = _profiles.first();
        _setActiveProfileInternal(def);
    }

    emit sourcesListChanged();
    emit optionsListChanged();
    emit profilesChanged();

    connect(_joystick, &Joystick::axisValuesPolled,   this, &RCMappingManager::onAxisValuesPolled);
    connect(_joystick, &Joystick::buttonValuesPolled, this, &RCMappingManager::onButtonValuesPolled);
}

void RCMappingManager::_initSourcesAndOptions() {
    const int count = static_cast<int>(RCMappingSourceType::COUNT);
    _sourcesList.clear();
    _optionsCounts.resize(count);
    for (int i = 0; i < count; i++) {
        _sourcesList.append(toString(static_cast<RCMappingSourceType>(i)));
    }

    _optionsList.resize(count);

    _optionsList[static_cast<int>(RCMappingSourceType::Unset)].clear();
    _optionsCounts[static_cast<int>(RCMappingSourceType::Unset)] = 0;

    auto& axisList = _optionsList[static_cast<int>(RCMappingSourceType::JoystickAxis)];
    for (int i = 0; i < _joystick->axisCount(); i++) {
        axisList.append(QString("Axis") + QString::number(i));
    }
    _optionsCounts[static_cast<int>(RCMappingSourceType::JoystickAxis)] = axisList.size();

    auto& btnList = _optionsList[static_cast<int>(RCMappingSourceType::JoystickButton)];
    for (int i = 0; i < _joystick->totalButtonCount(); i++) {
        btnList.append(QString("Button") + QString::number(i));
    }
    _optionsCounts[static_cast<int>(RCMappingSourceType::JoystickButton)] = btnList.size();

    auto& fixedList = _optionsList[static_cast<int>(RCMappingSourceType::Fixed)];
    fixedList.append("Fixed");
    _optionsCounts[static_cast<int>(RCMappingSourceType::Fixed)] = 1;
}

void RCMappingManager::_loadBuiltInProfiles() {
    bool hasDefault = false;

    QFile f(":/RCMappingManager/profiles.json");
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        const QJsonArray arr = doc.array();
        for (const auto& v : arr) {
            auto* p = new RCMappingProfile(this);
            p->setOptionsCounts(_optionsCounts);
            if (p->loadFromJson(v.toObject())) {
                p->setBuiltIn(true);
                if (p->name() == "Default") {
                    hasDefault = true;
                }
                _profiles.append(p);
            } else {
                delete p;
            }
        }
    } else {
        qCWarning(RCMappingManagerLog) << "Built-in profiles.json not found in resources";
    }

    if (!hasDefault) {
        auto* def = new RCMappingProfile(this);
        def->setOptionsCounts(_optionsCounts);
        def->generateDefault();
        def->setBuiltIn(true);
        _profiles.prepend(def);
    }
}

void RCMappingManager::_loadUserProfiles() {
    QSettings s;
    s.beginGroup(_userProfilesGroup);
    const QStringList names = s.value("names").toStringList();
    for (const QString& n : names) {
        const QByteArray json = s.value(n).toByteArray();
        if (json.isEmpty()) continue;
        const QJsonDocument doc = QJsonDocument::fromJson(json);
        auto* p = new RCMappingProfile(this);
        p->setOptionsCounts(_optionsCounts);
        if (p->loadFromJson(doc.object())) {
            p->setBuiltIn(false);
            _profiles.append(p);
        } else {
            delete p;
        }
    }
    s.endGroup();
}

void RCMappingManager::_saveProfile(RCMappingProfile* p) {
    if (!p || p->isBuiltIn()) return;

    QSettings s;
    s.beginGroup(_userProfilesGroup);
    QStringList names = s.value("names").toStringList();
    if (!names.contains(p->name())) {
        names.append(p->name());
    }
    s.setValue("names", names);
    s.setValue(p->name(), QJsonDocument(p->toJson()).toJson(QJsonDocument::Compact));
    s.endGroup();
}

void RCMappingManager::_saveManagerSettings() {
    QSettings s;
    s.beginGroup(_settingsGroup);
    s.setValue(_isAdvancedModeKey, _isAdvancedMode);
    s.setValue(_activeProfileKey, _activeProfile ? _activeProfile->name() : QString());
    s.endGroup();
}

void RCMappingManager::_loadManagerSettings() {
    QSettings s;
    s.beginGroup(_settingsGroup);
    _isAdvancedMode = s.value(_isAdvancedModeKey, false).toBool();
    const QString activeName = s.value(_activeProfileKey).toString();
    s.endGroup();

    if (!activeName.isEmpty()) {
        if (auto* p = _findProfile(activeName)) {
            _setActiveProfileInternal(p);
        }
    }
    emit isAdvancedModeChanged();
}

RCMappingProfile* RCMappingManager::_findProfile(const QString& name) const {
    for (auto* p : _profiles) {
        if (p->name() == name) {
            return p;
        }
    }
    return nullptr;
}

void RCMappingManager::_setActiveProfileInternal(RCMappingProfile* p) {
    if (_activeProfile == p) return;

    if (_activeProfile) {
        _activeProfile->stopAllCalibration();
        disconnect(_activeProfile, nullptr, this, nullptr);
    }
    _activeProfile = p;

    if (_activeProfile) {
        connect(_activeProfile, &RCMappingProfile::calibrationSecondsChanged, this, &RCMappingManager::calibrationSecondsChanged);
        connect(_activeProfile, &RCMappingProfile::modified, this, [this]() {
            _saveProfile(_activeProfile);
        });
    }

    emit activeProfileChanged();
    emit calibrationSecondsChanged();

    _saveManagerSettings();
}

void RCMappingManager::setActiveProfile(const QString& name) {
    if (auto* p = _findProfile(name)) {
        _setActiveProfileInternal(p);
    }
}

bool RCMappingManager::copyProfile(const QString& newName) {
    if (!_activeProfile) {
        qCWarning(RCMappingManagerLog) << "No profile to copy";
        return false;
    }
    if (newName.isEmpty()) {
        qCWarning(RCMappingManagerLog) << "No profile name specified";
        return false;
    }
    if (_findProfile(newName)) {
        qCWarning(RCMappingManagerLog) << "Profile with this name already exist:" << newName;
        return false;
    }

    QJsonObject obj = _activeProfile->toJson();
    obj["name"]     = newName;
    obj["baseName"] = _activeProfile->name();

    auto* real = new RCMappingProfile(this);
    real->setOptionsCounts(_optionsCounts);
    if (!real->loadFromJson(obj)) {
        delete real;
        return false;
    }
    real->setBuiltIn(false);

    _profiles.append(real);
    _saveProfile(real);
    emit profilesChanged();
    return true;
}

bool RCMappingManager::deleteProfile(const QString& name) {
    for (int i = 0; i < _profiles.size(); i++) {
        auto* p = _profiles[i];
        if (p->name() != name || p->isBuiltIn()) continue;

        if (p == _activeProfile) {
            auto* def = _findProfile("Default");
            _setActiveProfileInternal(def ? def : (_profiles.size() > 1 ? _profiles.first() : nullptr));
        }
        _profiles.removeAt(i);
        p->deleteLater();

        QSettings s;
        s.beginGroup(_userProfilesGroup);
        QStringList names = s.value("names").toStringList();
        names.removeAll(name);
        s.setValue("names", names);
        s.remove(name);
        s.endGroup();

        emit profilesChanged();
        return true;
    }
    return false;
}

QVariant RCMappingManager::activeProfile() const {
    return _activeProfile ? QVariant::fromValue<QObject*>(_activeProfile) : QVariant();
}

QVariantList RCMappingManager::profiles() const {
    QVariantList list;
    for (auto* p : _profiles) {
        if (!_currentSystemId.isEmpty() && !p->applicableSystems().isEmpty()
            && !p->applicableSystems().contains(_currentSystemId))
            continue;
        list.append(QVariant::fromValue<QObject*>(p));
    }
    return list;
}

QVector<int> RCMappingManager::calibrationSeconds() const {
    if (!_activeProfile) return QVector<int>(cMaxRcChannels, 0);
    return _activeProfile->calibrationSeconds();
}

void RCMappingManager::setAdvancedMode(bool state) {
    if (_isAdvancedMode == state) return;
    _isAdvancedMode = state;
    emit isAdvancedModeChanged();
    _saveManagerSettings();
}

void RCMappingManager::setCurrentSystemId(const QString& id) {
    if (_currentSystemId == id) return;
    _currentSystemId = id;
    emit currentSystemIdChanged();
    emit profilesChanged();
}

// ---------------------------------------------------------------------------
// Calibration (proxied to active profile)
// ---------------------------------------------------------------------------

void RCMappingManager::calibrateMapping(int idx) {
    if (!_activeProfile || _activeProfile->isBuiltIn()) {
        qCWarning(RCMappingManagerLog) << "Cannot calibrate built-in profile";
        return;
    }
    _activeProfile->calibrateMapping(idx);
}

void RCMappingManager::stopCalibratingMapping(int idx) {
    if (!_activeProfile) return;
    _activeProfile->stopCalibratingMapping(idx);
}

// ---------------------------------------------------------------------------
// Runtime mapping
// ---------------------------------------------------------------------------

float RCMappingManager::getMappedValue(int idx, float def, bool allowInv) {
    if (!_activeProfile) return def;
    return _activeProfile->mappedValue(idx, def, allowInv);
}

void RCMappingManager::onAxisValuesPolled(QVector<int> values) {
    if (!_activeProfile) return;
    const auto src = _activeProfile->sourceIndexes();
    const auto opt = _activeProfile->optionIndexes();
    const int axisType = static_cast<int>(RCMappingSourceType::JoystickAxis);

    for (int i = 0; i < cMaxRcChannels; i++) {
        if (src[i] != axisType) continue;
        if (opt[i] < 0 || opt[i] >= values.size()) continue;
        _activeProfile->setRawValue(i, static_cast<float>(values[opt[i]]));
    }
}

void RCMappingManager::onButtonValuesPolled(QVector<int> values) {
    if (!_activeProfile) return;
    const auto src = _activeProfile->sourceIndexes();
    const auto opt = _activeProfile->optionIndexes();
    const int btnType = static_cast<int>(RCMappingSourceType::JoystickButton);

    for (int i = 0; i < cMaxRcChannels; i++) {
        if (src[i] != btnType) continue;
        if (opt[i] < 0 || opt[i] >= values.size()) continue;
        _activeProfile->setRawValue(i, static_cast<float>(values[opt[i]]));
    }
}

// ---------------------------------------------------------------------------
// Validation
// ---------------------------------------------------------------------------

QString RCMappingManager::getValidationErrorString() {
    if (!_activeProfile) return QString();
    return _activeProfile->validationErrorString();
}

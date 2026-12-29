#pragma once
#include <QVector>
#include <QStringList>
#include <QVariantList>
#include <QJsonObject>

#include "QGCLoggingCategory.h"
#include "Vehicle.h"

Q_DECLARE_LOGGING_CATEGORY(RCMappingManagerLog)

class Joystick;
class RCMappingProfile;

class RCMappingManager : public QObject {
    Q_OBJECT

public:
    static const int cMaxRcChannels = Vehicle::cMaxRcChannels;

    RCMappingManager(Joystick* joystick);
    ~RCMappingManager();

    void init();

    float getMappedValue(int mappingIndex, float defaultValue = 1000.0f, bool allowInvalidated = true);

    Q_PROPERTY(int                     mappingsCount         READ mappingsCount       CONSTANT                                                          )
    Q_PROPERTY(bool                    isAdvancedMode        READ isAdvancedMode      NOTIFY isAdvancedModeChanged                                      )
    Q_PROPERTY(QVariant                activeProfile         READ activeProfile       NOTIFY activeProfileChanged                                       )
    Q_PROPERTY(QVariantList            profiles              READ profiles            NOTIFY profilesChanged                                            )
    Q_PROPERTY(QString                 currentSystemId       READ currentSystemId     WRITE  setCurrentSystemId           NOTIFY currentSystemIdChanged )
    Q_PROPERTY(QStringList             sourcesList           READ sourcesList         NOTIFY sourcesListChanged                                         )
    Q_PROPERTY(QVector<QStringList>    optionsList           READ optionsList         NOTIFY optionsListChanged                                         )
    Q_PROPERTY(QVector<int>            calibrationSeconds    READ calibrationSeconds  NOTIFY calibrationSecondsChanged                                  )

    Q_INVOKABLE void setActiveProfile(const QString& name);
    Q_INVOKABLE bool copyProfile(const QString& newName);
    Q_INVOKABLE bool deleteProfile(const QString& name);

    Q_INVOKABLE void calibrateMapping(int idx);
    Q_INVOKABLE void stopCalibratingMapping(int idx);

    Q_INVOKABLE void setAdvancedMode(bool state);
    Q_INVOKABLE void setCurrentSystemId(const QString& id);

    int                  mappingsCount      () const { return cMaxRcChannels; }
    bool                 isAdvancedMode     () const { return _isAdvancedMode; }
    QVariant             activeProfile      () const;
    QVariantList         profiles           () const;
    QString              currentSystemId    () const { return _currentSystemId; }
    QStringList          sourcesList        () const { return _sourcesList; }
    QVector<QStringList> optionsList        () const { return _optionsList; }
    QVector<int>         calibrationSeconds () const;

    QString getValidationErrorString();

signals:
    void isAdvancedModeChanged();
    void activeProfileChanged();
    void profilesChanged();
    void currentSystemIdChanged();
    void sourcesListChanged();
    void optionsListChanged();
    void calibrationSecondsChanged();

public slots:
    void onAxisValuesPolled(QVector<int> values);
    void onButtonValuesPolled(QVector<int> values);

private:
    void _initSourcesAndOptions();
    void _loadBuiltInProfiles();
    void _loadUserProfiles();
    void _saveManagerSettings();
    void _loadManagerSettings();
    void _saveProfile(RCMappingProfile* p);
    void _setActiveProfileInternal(RCMappingProfile* p);
    RCMappingProfile* _findProfile(const QString& name) const;

    Joystick*            _joystick = nullptr;
    bool                 _isAdvancedMode = false;
    QString              _currentSystemId;
    QStringList          _sourcesList;
    QVector<QStringList> _optionsList;
    QVector<int>         _optionsCounts;

    QVector<RCMappingProfile*> _profiles;
    RCMappingProfile*          _activeProfile = nullptr;

    static constexpr const char* _settingsGroup        = "RCMappingManager";
    static constexpr const char* _isAdvancedModeKey    = "MappingManagerAdvancedMode";
    static constexpr const char* _activeProfileKey     = "ActiveProfile";
    static constexpr const char* _userProfilesGroup    = "RCMappingUserProfiles";
};

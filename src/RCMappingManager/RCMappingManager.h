/// @file RCMappingManager.h

#pragma once

#include "QGCLoggingCategory.h"
#include "Vehicle.h"

#include <QVector>
#include <QStringList>
#include <QVariantList>
#include <QmlObjectListModel.h>

#include "RCRangeMapper.h"

Q_DECLARE_LOGGING_CATEGORY(RCMappingManagerLog)

class Joystick;

class RCMappingManager : public QObject {
    Q_OBJECT

public:
    static const int cMaxRcChannels = Vehicle::cMaxRcChannels;

    RCMappingManager(Joystick* joystick);
    ~RCMappingManager();

    void init();

    float getMappedValue(int mappingIndex, float defaultValue = 1000.0f, bool allowInvalidated = true);

    Q_PROPERTY(int                  mappingsCount         READ mappingsCount         CONSTANT)
    Q_PROPERTY(bool                 isAdvancedMode        READ isAdvancedMode        NOTIFY isAdvancedModeChanged)
    Q_PROPERTY(QStringList          sourcesList           READ sourcesList           NOTIFY sourcesListChanged)
    Q_PROPERTY(QVector<QStringList> optionsList           READ optionsList           NOTIFY optionsListChanged)
    Q_PROPERTY(QVector<int>         sourceIndexes         READ sourceIndexes         NOTIFY sourceIndexesChanged)
    Q_PROPERTY(QVector<int>         optionIndexes         READ optionIndexes         NOTIFY optionIndexesChanged)
    Q_PROPERTY(QVariantList         mappersModel          READ mappersModel          NOTIFY mappersModelChanged)
    Q_PROPERTY(QVector<bool>        manualSetFlags        READ manualSetFlags        NOTIFY manualSetFlagsChanged)
    Q_PROPERTY(QVector<int>         calibrationSeconds    READ calibrationSeconds    NOTIFY calibrationSecondsChanged)
    Q_PROPERTY(QVector<bool>        checks                READ checks                NOTIFY checksChanged)
    Q_PROPERTY(QVector<float>       checkMins             READ checkMins             NOTIFY checkMinsChanged)
    Q_PROPERTY(QVector<float>       checkMaxs             READ checkMaxs             NOTIFY checkMaxsChanged)

    Q_INVOKABLE void setAdvancedMode (bool state);

    Q_INVOKABLE void setSourceIndex         (int mappingIndex, int sourceIndex);
    Q_INVOKABLE void setOptionIndex         (int mappingIndex, int optionIndex);
    Q_INVOKABLE void setManualSetFlag       (int mappingIndex, bool state);
    Q_INVOKABLE void resetMapping           (int mappingIndex, bool save = true);
    Q_INVOKABLE void resetToDefault         (bool save = true);
    Q_INVOKABLE void resetMappingsToDefault (bool save = true);
    Q_INVOKABLE void resetChecksToDefault   (bool save = true);

    Q_INVOKABLE void calibrateMapping       (int mappingIndex);
    Q_INVOKABLE void stopCalibratingMapping (int mappingIndex);

    Q_INVOKABLE void setInMin      (int mappingIndex, float value);
    Q_INVOKABLE void setInMax      (int mappingIndex, float value);
    Q_INVOKABLE void setOutMin     (int mappingIndex, float value);
    Q_INVOKABLE void setOutMax     (int mappingIndex, float value);
    Q_INVOKABLE void setIsReversed (int mappingIndex, bool state);
    Q_INVOKABLE void setIsClamping (int mappingIndex, bool state);
    Q_INVOKABLE void setCheck      (int mappingIndex, bool state);
    Q_INVOKABLE void setCheckMin   (int mappingIndex, float value);
    Q_INVOKABLE void setCheckMax   (int mappingIndex, float value);

    int                  mappingsCount      () const { return _mappersModel.size(); }
    bool                 isAdvancedMode     () const { return _isAdvancedMode; }
    QStringList          sourcesList        () const { return _sourcesList; }
    QVector<QStringList> optionsList        () const { return _optionsList; }
    QVector<int>         sourceIndexes      () const { return _sourceIndexes; }
    QVector<int>         optionIndexes      () const { return _optionIndexes; }
    QVariantList         mappersModel       () const { return _mappersModel; }
    QVector<bool>        manualSetFlags     () const { return _manualSetFlags; }
    QVector<int>         calibrationSeconds () const { return _calibrationSeconds; }
    QVector<bool>        checks             () const { return _checks; }
    QVector<float>       checkMins          () const { return _checkMins; }
    QVector<float>       checkMaxs          () const { return _checkMaxs; }

    // return emty string if no errors
    QString getValidationErrorString();

signals:
    void isAdvancedModeChanged     ();
    void sourcesListChanged        ();
    void optionsListChanged        ();
    void sourceIndexesChanged      ();
    void optionIndexesChanged      ();
    void mappersModelChanged       ();
    void manualSetFlagsChanged     ();
    void calibrationSecondsChanged ();
    void checksChanged             ();
    void checkMinsChanged          ();
    void checkMaxsChanged          ();

private:
    Joystick*        _joystick;

    bool             _isAdvancedMode = false;
    QVector<bool>    _manualSetFlags;
    QVector<QTimer*> _calibrationTimers;
    QVector<int>     _calibrationSeconds;

    QStringList          _sourcesList;
    QVector<QStringList> _optionsList;
    QVector<int>         _sourceIndexes;
    QVector<int>         _optionIndexes;
    QVariantList         _mappersModel;

    QVector<bool>  _checks;
    QVector<float> _checkMins;
    QVector<float> _checkMaxs;

    void _saveSettings();
    void _loadSettings();

    void _updateMappings      ();
    void _updateMapping       (int32_t mappingIndex);
    void _updateMappingRanges (int32_t mappingIndex);
    void _updateMappedValue   (int32_t mappingIndex);
    bool _isMappingValid      (int32_t mappingIndex);

    void _setMappingRawValue (int32_t mappingIndex, float value);

public slots:
    void onAxisValuesPolled   (QVector<int> values);
    void onButtonValuesPolled (QVector<int> values);

private:    
    static inline const char* _settingsGroup     = "RCMappingManager";
    static inline const char* _isAdvancedModeKey = "MappingManagerAdvancedMode";
    static inline const char* _sourceIndexKey    = "Mapping%1SourceIndex";
    static inline const char* _optionIndexKey    = "Mapping%1OptionIndex";
    static inline const char* _manualSetFlagKey  = "Mapping%1ManualSet";
    static inline const char* _inMinKey          = "Mapping%1InMin";
    static inline const char* _inMaxKey          = "Mapping%1InMax";
    static inline const char* _outMinKey         = "Mapping%1OutMin";
    static inline const char* _outMaxKey         = "Mapping%1OutMax";
    static inline const char* _isReversedKey     = "Mapping%1IsReversed";
    static inline const char* _isClampingKey     = "Mapping%1IsClamping";
    static inline const char* _isCheckKey        = "Mapping%1Check";
    static inline const char* _isCheckMinKey     = "Mapping%1CheckMin";
    static inline const char* _isCheckMaxKey     = "Mapping%1CheckMax";
};

#include "RCMappingSourceType.h"

QString toString(RCMappingSourceType t) {
    switch (t) {
    case RCMappingSourceType::JoystickAxis:   return "JoystickAxis";
    case RCMappingSourceType::JoystickButton: return "JoystickButton";
    case RCMappingSourceType::Fixed:          return "Fixed";
    default:                                  return "Unset";
    }
}

RCMappingSourceType fromString(const QString& s) {
    if (s.compare("JoystickAxis",   Qt::CaseInsensitive) == 0) return RCMappingSourceType::JoystickAxis;
    if (s.compare("JoystickButton", Qt::CaseInsensitive) == 0) return RCMappingSourceType::JoystickButton;
    if (s.compare("Fixed",          Qt::CaseInsensitive) == 0) return RCMappingSourceType::Fixed;
    return RCMappingSourceType::Unset;
}

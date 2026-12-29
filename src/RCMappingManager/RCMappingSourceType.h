/// @file RCMappingSourceType.h

#pragma once

#include <cstdint>

#include <QString>

enum class RCMappingSourceType : int32_t {
    Unset = 0,
    JoystickAxis,
    JoystickButton,
    Fixed,
    COUNT
};

QString toString(RCMappingSourceType t);
RCMappingSourceType fromString(const QString& s);

#include "TestMessageInfo.h"

TestMessageInfo::TestMessageInfo(QString name,
                                 quint32 msgid,
                                 std::function<void(mavlink_message_t&)> packCallback,
                                 quint32 commandId)
    : _name(std::move(name))
    , _msgid(msgid)
    , _commandId(commandId)
    , _packCallback(std::move(packCallback)) {}

QString TestMessageInfo::name() const {
    return _name;
}

quint32 TestMessageInfo::msgid() const {
    return _msgid;
}

quint32 TestMessageInfo::commandId() const {
    return _commandId;
}

bool TestMessageInfo::active() const {
    return _active;
}

void TestMessageInfo::setActive(bool state) {
    if (_active == state) {
        return;
    }
    _active = state;
    emit activeChanged();
}

void TestMessageInfo::packMessage(mavlink_message_t& msg) {
    if (!_packCallback) {
        return;
    }
    _packCallback(msg);
}

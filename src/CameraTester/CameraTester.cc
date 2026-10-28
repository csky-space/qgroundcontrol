#include "CameraTester.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QSettings>
#include <QQuickWindow>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QEventLoop>
#include <QRandomGenerator>

#include "ScreenToolsController.h"
#include "QGCToolbox.h"
#include "QGCCorePlugin.h"
#include "QGCOptions.h"
#include "Settings/SettingsManager.h"

QGC_LOGGING_CATEGORY(CameraTesterLog, "CameraTesterLog")

CameraTester::CameraTester(QGCApplication* app, QGCToolbox* toolbox) :
    QGCTool(app, toolbox) {}

CameraTester::~CameraTester() {}

void CameraTester::setToolbox(QGCToolbox *toolbox) {
    QGCTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<CameraTester>("QGroundControl.cameraTester", 1, 0, "CameraTester", "Reference only");
}

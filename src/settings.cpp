#include "settings.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

SettingsManager::SettingsManager(QObject *parent) : QObject(parent) { load(); }

QString SettingsManager::filePath() const {
    QString p = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    QDir().mkpath(p);
    return p + "/SnapWrapDZ_settings.json";
}

void SettingsManager::load() {
    QFile f(filePath());
    if (f.open(QIODevice::ReadOnly)) {
        QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
        f.close();
        for (auto it = obj.begin(); it != obj.end(); ++it)
            m_settings[it.key()] = it.value().toString();
    }
    if (!m_settings.contains("language")) m_settings["language"] = "en";
    if (!m_settings.contains("app_name")) m_settings["app_name"] = "myapp";
    if (!m_settings.contains("project_type")) m_settings["project_type"] = "cpp";
    if (!m_settings.contains("version")) m_settings["version"] = "1.0.0";
}

void SettingsManager::save() {
    QJsonObject obj;
    for (auto it = m_settings.begin(); it != m_settings.end(); ++it)
        obj[it.key()] = it.value();
    QFile f(filePath());
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
        f.close();
    }
}

QString SettingsManager::get(const QString &key, const QString &def) const {
    return m_settings.value(key, def);
}

void SettingsManager::set(const QString &key, const QString &value) {
    m_settings[key] = value;
}

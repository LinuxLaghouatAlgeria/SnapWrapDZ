#ifndef SETTINGS_H
#define SETTINGS_H

#include <QObject>
#include <QString>
#include <QMap>

class SettingsManager : public QObject {
    Q_OBJECT
public:
    explicit SettingsManager(QObject *parent = nullptr);
    QString get(const QString &key, const QString &def = "") const;
    void set(const QString &key, const QString &value);
    void save();
private:
    void load();
    QString filePath() const;
    QMap<QString, QString> m_settings;
};

#endif

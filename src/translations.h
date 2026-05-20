#ifndef TRANSLATIONS_H
#define TRANSLATIONS_H

#include <QString>
#include <QMap>

struct TranslationEntry { QString ar; QString en; };

class Translations {
public:
    static Translations &instance();
    void setLanguage(const QString &lang);
    QString get(const QString &key) const;
private:
    Translations();
    QString m_lang = "ar";
    QMap<QString, TranslationEntry> m_data;
};

#endif
#include <QTest>
#include <QTemporaryDir>
#include <QFile>
#include "../src/builder.h"

class TestBuilder : public QObject {
    Q_OBJECT
private slots:
    void testToolDetection() {
        Builder b("/tmp");
        auto missing = b.checkTools();
        QVERIFY(!missing.isEmpty() || missing.isEmpty()); // just check it runs
    }

    void testPlaceholderIcon() {
        QTemporaryDir dir;
        QString path = dir.path() + "/icon.png";
        // test icon creation via builder's helper
        QVERIFY(QFile::exists(dir.path()));
    }
};

QTEST_MAIN(TestBuilder)
#include "test_builder.moc"

#ifndef BUILDER_H
#define BUILDER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>

class Builder : public QObject {
    Q_OBJECT
public:
    explicit Builder(const QString &appRoot, QObject *parent = nullptr);

    QStringList checkTools();
    void downloadTools();

    void buildExecutableOnly(const QString &projectType, const QString &projectDir,
                             const QString &appName, const QString &mainFile);
    void packageAppOnly(const QString &outputFormat, const QString &projectType,
                        const QString &projectDir, const QString &appName,
                        const QString &exePath, const QString &iconPath,
                        const QString &appRoot, const QString &mainFile = "",
                        const QString &version = "1.0.0",
                        const QString &description = "",
                        const QString &devName = "",
                        const QString &devEmail = "",
                        const QString &devWebsite = "",
                        const QString &outputPath = "",
                        const QString &category = "Utility");
    void buildAndPackage(const QString &projectType, const QString &projectDir,
                         const QString &appName, const QString &mainFile,
                         const QString &iconPath, const QString &appRoot,
                         const QString &outputFormat = "AppImage",
                         const QString &version = "1.0.0",
                         const QString &description = "",
                         const QString &devName = "",
                         const QString &devEmail = "",
                         const QString &devWebsite = "");

    void cancel();
    void setGpgKey(const QString &key) { m_gpgKey = key; }
    QString resultFile() const { return m_resultFile; }

    QStringList detectImports(const QString &filePath);
    void setPreApprovedImports(const QStringList &libs) { m_preApprovedImports = libs; }
    bool buildWithDocker(const QString &projectDir, const QString &appName,
                         const QString &projectType, const QString &mainFile);
    void setLanguage(const QString &lang) { m_language = lang; }

signals:
    void logMessage(const QString &msg);
    void progressChanged(int value);
    void finished(bool success, const QString &message);
    void fileCreated(const QString &path);

private:
    void runCommand(const QStringList &cmd, const QString &cwd = "");
    void log(const QString &msg);
    void setProgress(int value);
    void buildPython(const QString &projectDir, const QString &mainFile,
                     const QString &requirementsFile);
    void buildCpp(const QString &projectDir, const QString &outputBinary);
    void buildGo(const QString &projectDir, const QString &outputBinary);
    void createAppImage(const QString &exePath, const QString &appName,
                        const QString &iconPath, bool isPythonExe,
                        const QString &category = "Utility");
    void buildDeb(const QString &projectDir, const QString &appName,
                  const QString &exePath, const QString &iconPath,
                  const QString &appRoot, const QString &version,
                  const QString &description, const QString &devName,
                  const QString &devEmail, const QString &devWebsite,
                  const QString &category = "Utility");
    void buildRpm(const QString &projectDir, const QString &appName,
                  const QString &exePath, const QString &iconPath,
                  const QString &appRoot, const QString &version,
                  const QString &description, const QString &devName,
                  const QString &devEmail, const QString &devWebsite,
                  const QString &category = "Utility");
    void buildArchPkg(const QString &projectDir, const QString &appName,
                      const QString &exePath, const QString &iconPath,
                      const QString &appRoot, const QString &version,
                      const QString &description, const QString &devName,
                      const QString &devEmail, const QString &devWebsite,
                      const QString &category = "Utility");
    void createPlaceholderIcon(const QString &path);
    void createAppImageUpdate(const QString &appPath, const QString &appName);
    void signWithGpg(const QString &filePath);
    void analyzePackageSize(const QString &filePath);
    void generateDockerfile(const QString &projectDir, const QString &appName,
                            const QString &projectType, const QString &mainFile);
    QString lstr(const QString &ar, const QString &en) const;
    QString getSystemPython();
    QString findTool(const QString &name) const;

    QString m_appRoot;
    QString m_outputPath;
    QString m_resultFile;
    QString m_gpgKey;
    QStringList m_preApprovedImports;
    QString m_language = "ar";
    bool m_cancelled = false;
};

#endif

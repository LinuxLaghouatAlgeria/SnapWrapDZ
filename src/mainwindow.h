#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QShortcut>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QCheckBox>
#include <QListWidget>
#include <QDialog>
#include <QGroupBox>
#include <QLabel>
#include <QProgressBar>
#include <QPlainTextEdit>
#include <QThread>
#include <QSystemTrayIcon>
#include <QTimer>
#include <functional>
#include "builder.h"
#include "settings.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;

private slots:
    void onSwitchLanguage();
    void onToggleTheme();
    void onTypeChanged(int);
    void onBrowseProject();
    void onBrowseIcon();
    void onClearIcon();
    void onBrowseExe();
    void onClearExe();
    void onDownloadTools();
    void onBuildExecutable();
    void onBuildAndPackage();
    void onPackageApp();
    void onCleanProject();
    void onOpenOutput();
    void onCopyLogs();
    void onSaveProject();
    void onLoadProject();
    void onFilterLog();
    void onFilterTextChanged(const QString &);
    void onBrowseOutput();
    void onPreviewDescription();
    void onClearAllFields();

private:
    void setupUi();
    void applyLanguage();
    void applyTheme();
    void initSettings();
    void saveSettings();
    QString t(const QString &key) const;
    QString msg(const QString &ar, const QString &en) const;
    bool validateInputs();
    void log(const QString &msg, int level = 0);
    QString appRoot() const;
    void setControlsEnabled(bool enabled);
    void runBuilder(std::function<void()> task);
    void updateActionBtnText();
    void showNotification(const QString &title, const QString &msg);
    void checkToolVersions();
    QStringList suggestLibrariesDialog(const QStringList &detected);

    QLineEdit *m_nameEntry = nullptr, *m_appIdEntry = nullptr;
    QLineEdit *m_projectEntry = nullptr, *m_iconEntry = nullptr;
    QLineEdit *m_exeEntry = nullptr;
    QLineEdit *m_versionEntry = nullptr, *m_descEntry = nullptr, *m_dateEntry = nullptr;
    QLineEdit *m_devNameEntry = nullptr, *m_emailEntry = nullptr;
    QLineEdit *m_websiteEntry = nullptr;
    QLineEdit *m_outputPathEntry = nullptr;
    QLineEdit *m_logFilterEdit = nullptr;

    QComboBox *m_typeCombo = nullptr;
    QComboBox *m_formatCombo = nullptr;
    QComboBox *m_logLevelCombo = nullptr;
    QComboBox *m_themeCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QLineEdit *m_gpgKeyEntry = nullptr;

    QPushButton *m_buildBtn = nullptr;
    QPushButton *m_actionBtn = nullptr;
    QCheckBox *m_dockerCheck = nullptr;

    QPushButton *m_downloadBtn = nullptr, *m_copyLogsBtn = nullptr;
    QPushButton *m_cleanBtn = nullptr, *m_openOutputBtn = nullptr, *m_clearFieldsBtn = nullptr;
    QPushButton *m_browseBtn = nullptr, *m_iconBrowseBtn = nullptr;
    QPushButton *m_clearIconBtn = nullptr;
    QPushButton *m_browseExeBtn = nullptr, *m_clearExeBtn = nullptr;
    QPushButton *m_browseOutputBtn = nullptr, *m_previewDescBtn = nullptr, *m_cancelBtn = nullptr, *m_clearLogBtn = nullptr;

    QLabel *m_toolsStatus = nullptr;
    QLabel *m_progressLabel = nullptr;
    QLabel *m_progressEta = nullptr;
    QLabel *m_lblExe = nullptr, *m_lblFmt = nullptr, *m_lblStatusTitle = nullptr;
    QLabel *m_iconPreview = nullptr;
    QProgressBar *m_progress = nullptr;
    QPlainTextEdit *m_logText = nullptr;
    QSystemTrayIcon *m_tray = nullptr;

    QGroupBox *m_projectGroup = nullptr;
    QGroupBox *m_operationsGroup = nullptr;
    QGroupBox *m_statusGroup = nullptr, *m_logsGroup = nullptr;
    QGroupBox *m_advancedGroup = nullptr;
    QLabel *m_devNameLabel = nullptr, *m_emailLabel = nullptr, *m_websiteLabel = nullptr;

    QStringList m_logHistory;
    QString m_currentProjectDir, m_iconPath, m_exePath;
    QString m_language = "en";
    QString m_lastProjectFile;
    bool m_toolsAvailable = false;

    QMenu *m_menuFile = nullptr, *m_menuBuild = nullptr;
    QMenu *m_menuTools = nullptr, *m_menuHelp = nullptr;
    QAction *m_langAction = nullptr;
    QAction *m_darkAction = nullptr;

    bool m_darkMode = false;
    int m_logLevel = 0;
    QElapsedTimer m_buildTimer;

    SettingsManager *m_settings = nullptr;
    Builder *m_builder = nullptr;
    QThread *m_workerThread = nullptr;
    QTimer *m_filterTimer = nullptr;
    QShortcut *m_shortcutSave = nullptr, *m_shortcutOpen = nullptr, *m_shortcutBuild = nullptr;
};

#endif

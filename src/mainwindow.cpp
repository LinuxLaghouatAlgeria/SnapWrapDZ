#include "mainwindow.h"
#include "translations.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QElapsedTimer>
#include <functional>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QSpacerItem>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QDesktopServices>
#include <QUrl>
#include <QClipboard>
#include <QDate>
#include <QTimer>
#include <QPalette>
#include <QStyleFactory>
#include <QPixmap>
#include <QProcess>
#include <QDialogButtonBox>
#include <QListWidget>
#include <QCheckBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    m_settings = new SettingsManager(this);
    m_language = "en";
    m_settings->set("language", "en");
    Translations::instance().setLanguage(m_language);
    m_builder = new Builder(appRoot());
    setupUi();
    applyLanguage();
    initSettings();
    applyTheme();
    checkToolVersions();
    m_builder->setLanguage(m_language);
}

MainWindow::~MainWindow() {
    if (m_workerThread) { m_workerThread->quit(); m_workerThread->wait(); }
    delete m_builder;
}

QString MainWindow::t(const QString &key) const { return Translations::instance().get(key); }

void MainWindow::setupUi() {
    // ===================== MENU BAR =====================
    m_menuFile = menuBar()->addMenu(t("menu_file"));
    auto *actNew = m_menuFile->addAction(t("menu_new_project"), this, [this]() {
        // Reset fields to defaults
        m_currentProjectDir.clear(); m_projectEntry->clear(); m_iconPath.clear(); m_exePath.clear();
        m_nameEntry->setText("myapp"); m_appIdEntry->setText("com.example.myapp");
        m_versionEntry->setText("1.0.0"); m_descEntry->clear(); m_iconEntry->clear(); m_exeEntry->clear();
        m_outputPathEntry->setText(QDir::homePath() + "/SnapWrapDZ_output");
        m_progress->setValue(0); m_progressLabel->setText("0%"); m_progressEta->clear();
        m_logText->clear(); m_iconPreview->clear();
        m_devNameEntry->clear(); m_emailEntry->clear(); m_websiteEntry->clear();
        saveSettings();
        log(msg("مشروع جديد", "New project"));
    });
    actNew->setData("menu_new_project");
    auto *actOpen = m_menuFile->addAction(t("menu_open_project"), this, &MainWindow::onLoadProject);
    actOpen->setData("menu_open_project");
    auto *actSave = m_menuFile->addAction(t("menu_save_project"), this, &MainWindow::onSaveProject);
    actSave->setData("menu_save_project");
    m_menuFile->addSeparator();
    auto *actVersions = m_menuFile->addAction(t("menu_check_versions"), this, &MainWindow::checkToolVersions);
    actVersions->setData("menu_check_versions");
    m_menuFile->addSeparator();
    auto *actExit = m_menuFile->addAction(t("menu_exit"), qApp, &QApplication::quit);
    actExit->setData("menu_exit");

    m_menuBuild = menuBar()->addMenu(t("menu_build"));
    auto *actBuild = m_menuBuild->addAction(t("build_executable"), this, &MainWindow::onBuildExecutable);
    actBuild->setData("build_executable");
    auto *actBuildPkg = m_menuBuild->addAction(t("build_and_package"), this, &MainWindow::onBuildAndPackage);
    actBuildPkg->setData("build_and_package");

    m_menuTools = menuBar()->addMenu(t("menu_tools"));
    auto *actDownload = m_menuTools->addAction(t("download_tools"), this, &MainWindow::onDownloadTools);
    actDownload->setData("download_tools");
    auto *actClean = m_menuTools->addAction(t("clean_project"), this, &MainWindow::onCleanProject);
    actClean->setData("clean_project");
    auto *actCopy = m_menuTools->addAction(t("copy_logs"), this, &MainWindow::onCopyLogs);
    actCopy->setData("copy_logs");

    m_menuHelp = menuBar()->addMenu(t("menu_help"));
    m_darkAction = m_menuHelp->addAction(t("menu_dark_mode"));
    m_darkAction->setData("menu_dark_mode");
    m_darkAction->setCheckable(true);
    connect(m_darkAction, &QAction::triggered, this, &MainWindow::onToggleTheme);
    m_langAction = m_menuHelp->addAction(t("switch_language"));
    m_langAction->setData("switch_language");
    connect(m_langAction, &QAction::triggered, this, &MainWindow::onSwitchLanguage);
    m_menuHelp->addSeparator();
    auto *actAbout = m_menuHelp->addAction(t("menu_about"), this, [this]() {
        QMessageBox::about(this, t("menu_about"), t("about_text"));
    });
    actAbout->setData("menu_about");

    setMinimumSize(900, 700);
    resize(1100, 1080);
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout *mainL = new QVBoxLayout(central);
    mainL->setContentsMargins(15, 15, 15, 15);
    mainL->setSpacing(12);

    // ===================== SECTION 1: PROJECT SETUP =====================
    m_projectGroup = new QGroupBox(this);
    QVBoxLayout *projL = new QVBoxLayout(m_projectGroup);
    projL->setSpacing(8);

    // Developer info row (shared across sections)
    QHBoxLayout *devRow = new QHBoxLayout();
    m_devNameLabel = new QLabel(t("dev_name"), this);
    m_devNameEntry = new QLineEdit(this); m_devNameEntry->setFixedWidth(220); m_devNameEntry->setPlaceholderText(t("dev_name"));
    devRow->addWidget(m_devNameLabel);
    devRow->addWidget(m_devNameEntry);
    devRow->addSpacing(8);
    m_emailLabel = new QLabel(t("dev_email"), this);
    m_emailEntry = new QLineEdit(this); m_emailEntry->setFixedWidth(220); m_emailEntry->setPlaceholderText("user@example.com");
    devRow->addWidget(m_emailLabel);
    devRow->addWidget(m_emailEntry);
    devRow->addSpacing(8);
    m_websiteLabel = new QLabel(t("dev_website"), this);
    m_websiteEntry = new QLineEdit(this); m_websiteEntry->setFixedWidth(220); m_websiteEntry->setPlaceholderText("https://");
    devRow->addWidget(m_websiteLabel);
    devRow->addWidget(m_websiteEntry);
    devRow->addStretch();
    projL->addLayout(devRow);

    // Row 1: App Name + App ID
    QHBoxLayout *r1 = new QHBoxLayout();
    QLabel *lblName = new QLabel(this); lblName->setFixedWidth(110); lblName->setText(t("app_name")); lblName->setProperty("trKey", "app_name"); r1->addWidget(lblName);
    m_nameEntry = new QLineEdit(this); m_nameEntry->setFixedWidth(250); r1->addWidget(m_nameEntry);
    r1->addSpacing(20);
    QLabel *lblAppId = new QLabel(this); lblAppId->setFixedWidth(110); lblAppId->setText(t("app_id")); lblAppId->setProperty("trKey", "app_id"); r1->addWidget(lblAppId);
    m_appIdEntry = new QLineEdit(this); m_appIdEntry->setFixedWidth(250); r1->addWidget(m_appIdEntry);
    r1->addStretch();
    projL->addLayout(r1);

    // Row 2: Project Type + Source
    QHBoxLayout *r2 = new QHBoxLayout();
    QLabel *lblType = new QLabel(this); lblType->setFixedWidth(110); lblType->setText(t("project_type")); lblType->setProperty("trKey", "project_type"); r2->addWidget(lblType);
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItems({"cpp", "go", "python", "qt"});
    m_typeCombo->setFixedWidth(120);
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onTypeChanged);
    r2->addWidget(m_typeCombo);
    r2->addSpacing(10);
    QLabel *lblSource = new QLabel(this); lblSource->setFixedWidth(110); lblSource->setText(t("select_project")); lblSource->setProperty("trKey", "select_project"); r2->addWidget(lblSource);
    m_projectEntry = new QLineEdit(this); m_projectEntry->setReadOnly(true); m_projectEntry->setFixedWidth(250); r2->addWidget(m_projectEntry);
    m_browseBtn = new QPushButton("...", this); m_browseBtn->setFixedWidth(35);
    connect(m_browseBtn, &QPushButton::clicked, this, &MainWindow::onBrowseProject);
    r2->addWidget(m_browseBtn);
    r2->addStretch();
    projL->addLayout(r2);

    // Row 3: Icon picker + Docker + Build button (all in one line)
    QHBoxLayout *r3 = new QHBoxLayout();
    QLabel *lblIcon = new QLabel(this); lblIcon->setFixedWidth(110); lblIcon->setText(t("select_icon")); lblIcon->setProperty("trKey", "select_icon"); r3->addWidget(lblIcon);
    m_iconEntry = new QLineEdit(this); m_iconEntry->setReadOnly(true); m_iconEntry->setFixedWidth(250);
    r3->addWidget(m_iconEntry);
    m_iconBrowseBtn = new QPushButton(this); m_iconBrowseBtn->setText(t("browse")); m_iconBrowseBtn->setFixedWidth(80);
    connect(m_iconBrowseBtn, &QPushButton::clicked, this, &MainWindow::onBrowseIcon);
    r3->addWidget(m_iconBrowseBtn);
    m_clearIconBtn = new QPushButton("X", this); m_clearIconBtn->setFixedWidth(28);
    connect(m_clearIconBtn, &QPushButton::clicked, this, &MainWindow::onClearIcon);
    r3->addWidget(m_clearIconBtn);
    m_iconPreview = new QLabel(this); m_iconPreview->setFixedSize(28, 28); m_iconPreview->setStyleSheet("border:1px solid #ccc;");
    r3->addWidget(m_iconPreview);
    r3->addSpacing(10);
    m_dockerCheck = new QCheckBox(t("docker_build"), this);
    r3->addWidget(m_dockerCheck);
    r3->addSpacing(6);
    m_buildBtn = new QPushButton(this); m_buildBtn->setFixedHeight(28); m_buildBtn->setFixedWidth(280);
    connect(m_buildBtn, &QPushButton::clicked, this, &MainWindow::onBuildExecutable);
    r3->addWidget(m_buildBtn);
    r3->addStretch();
    projL->addLayout(r3);

    // Advanced
    m_advancedGroup = new QGroupBox(t("advanced_settings"), this);
    QHBoxLayout *al = new QHBoxLayout(m_advancedGroup);
    QLabel *lv = new QLabel(this); lv->setFixedWidth(60); lv->setText(t("version_info")); lv->setProperty("trKey", "version_info"); al->addWidget(lv);
    m_versionEntry = new QLineEdit(this); m_versionEntry->setText("1.0.0"); m_versionEntry->setFixedWidth(70); al->addWidget(m_versionEntry);
    al->addSpacing(6);
    QLabel *ld = new QLabel(this); ld->setFixedWidth(50); ld->setText(t("description")); ld->setProperty("trKey", "description"); al->addWidget(ld);
    m_descEntry = new QLineEdit(this); m_descEntry->setFixedWidth(210); m_descEntry->setPlaceholderText(t("description")); al->addWidget(m_descEntry);
    al->addSpacing(6);
    QLabel *ldate = new QLabel(this); ldate->setFixedWidth(85); ldate->setText(t("release_date")); ldate->setProperty("trKey", "release_date"); al->addWidget(ldate);
    m_dateEntry = new QLineEdit(this); m_dateEntry->setFixedWidth(100);
    m_dateEntry->setText(QDate::currentDate().toString("yyyy-MM-dd"));
    al->addWidget(m_dateEntry);
    al->addSpacing(10);
    QLabel *lblTheme = new QLabel(t("theme"), this); lblTheme->setProperty("trKey", "theme");
    m_themeCombo = new QComboBox(this);
    m_themeCombo->addItems({t("theme_dark"), t("theme_light")});
    m_themeCombo->setFixedWidth(100);
    connect(m_themeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int idx) {
        m_darkMode = (idx == 0);
        if (m_darkAction) m_darkAction->setChecked(m_darkMode);
        applyTheme();
        saveSettings();
    });
    al->addWidget(lblTheme);
    al->addWidget(m_themeCombo);
    al->addSpacing(6);
    QLabel *lblCat = new QLabel(t("menu_category"), this); lblCat->setProperty("trKey", "menu_category");
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({"Utility", "Development", "Graphics", "Network", "Office", "AudioVideo", "Education", "Game", "System"});
    m_categoryCombo->setFixedWidth(130);
    al->addWidget(lblCat);
    al->addWidget(m_categoryCombo);
    al->addSpacing(8);
    m_previewDescBtn = new QPushButton(t("preview_desc"), this);
    connect(m_previewDescBtn, &QPushButton::clicked, this, &MainWindow::onPreviewDescription);
    al->addWidget(m_previewDescBtn);
    al->addSpacing(10);
    QLabel *lblGpg = new QLabel(t("gpg_key"), this); lblGpg->setProperty("trKey", "gpg_key");
    m_gpgKeyEntry = new QLineEdit(this); m_gpgKeyEntry->setFixedWidth(140);
    m_gpgKeyEntry->setPlaceholderText(t("gpg_key_placeholder"));
    connect(m_gpgKeyEntry, &QLineEdit::textChanged, this, [this]() {
        m_builder->setGpgKey(m_gpgKeyEntry->text().trimmed());
    });
    al->addWidget(lblGpg);
    al->addWidget(m_gpgKeyEntry);
    al->addStretch();
    projL->addWidget(m_advancedGroup);
    mainL->addWidget(m_projectGroup, 1);

    // ===================== SECTION 2: OPERATIONS =====================
    m_operationsGroup = new QGroupBox(this);
    QVBoxLayout *opsL = new QVBoxLayout(m_operationsGroup);
    opsL->setSpacing(8);

    // Row 1: Select built executable + Format + Package button (merged)
    QHBoxLayout *o1 = new QHBoxLayout();
    m_lblExe = new QLabel(this); m_lblExe->setFixedWidth(130);
    m_lblExe->setText(t("select_exe")); m_lblExe->setProperty("trKey", "select_exe"); o1->addWidget(m_lblExe);
    m_exeEntry = new QLineEdit(this); m_exeEntry->setReadOnly(true); m_exeEntry->setFixedWidth(180);
    o1->addWidget(m_exeEntry);
    m_browseExeBtn = new QPushButton(this); m_browseExeBtn->setText(t("browse")); m_browseExeBtn->setFixedWidth(60);
    connect(m_browseExeBtn, &QPushButton::clicked, this, &MainWindow::onBrowseExe);
    o1->addWidget(m_browseExeBtn);
    m_clearExeBtn = new QPushButton("X", this); m_clearExeBtn->setFixedWidth(24);
    connect(m_clearExeBtn, &QPushButton::clicked, this, &MainWindow::onClearExe);
    o1->addWidget(m_clearExeBtn);
    o1->addSpacing(15);
    m_lblFmt = new QLabel(this); m_lblFmt->setFixedWidth(60); m_lblFmt->setText(t("output_format")); m_lblFmt->setProperty("trKey", "output_format"); o1->addWidget(m_lblFmt);
    m_formatCombo = new QComboBox(this);
    m_formatCombo->addItems({"AppImage", ".deb", ".rpm", ".pkg.tar.zst", "Windows (.exe)"});
    m_formatCombo->setFixedWidth(130);
    connect(m_formatCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { updateActionBtnText(); });
    o1->addWidget(m_formatCombo);
    o1->addSpacing(10);
    m_actionBtn = new QPushButton(t("build_and_package"), this); m_actionBtn->setFixedHeight(28); m_actionBtn->setFixedWidth(200);
    connect(m_actionBtn, &QPushButton::clicked, this, &MainWindow::onBuildAndPackage);
    o1->addWidget(m_actionBtn);
    o1->addStretch();
    opsL->addLayout(o1);

    mainL->addWidget(m_operationsGroup, 1);

    // ===================== STATUS =====================
    m_statusGroup = new QGroupBox(this);
    QVBoxLayout *sl = new QVBoxLayout(m_statusGroup);
    QHBoxLayout *st = new QHBoxLayout();
    m_lblStatusTitle = new QLabel(this); m_lblStatusTitle->setStyleSheet("font-weight:bold;"); m_lblStatusTitle->setText(t("system_status")); st->addWidget(m_lblStatusTitle);
    m_toolsStatus = new QLabel("...", this); m_toolsStatus->setStyleSheet("color:orange;"); st->addWidget(m_toolsStatus);
    st->addStretch();
    sl->addLayout(st);
    QHBoxLayout *pr = new QHBoxLayout();
    m_progress = new QProgressBar(this); m_progress->setRange(0,100); m_progress->setValue(0);
    pr->addWidget(m_progress, 1);
    m_progressLabel = new QLabel("0%", this); m_progressLabel->setFixedWidth(40);
    pr->addWidget(m_progressLabel);
    m_progressEta = new QLabel("", this); m_progressEta->setFixedWidth(80);
    pr->addWidget(m_progressEta);
    m_cancelBtn = new QPushButton(t("cancel"), this); m_cancelBtn->setFixedWidth(70); m_cancelBtn->setEnabled(false);
    connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
        m_builder->cancel();
        log(msg("⛔ جاري الإلغاء...", "⛔ Cancelling..."));
        m_cancelBtn->setEnabled(false);
    });
    pr->addWidget(m_cancelBtn);
    sl->addLayout(pr);
    QHBoxLayout *outRow = new QHBoxLayout();
    QLabel *lblOut = new QLabel(t("output_path"), this); lblOut->setProperty("trKey", "output_path");
    m_outputPathEntry = new QLineEdit(this); m_outputPathEntry->setReadOnly(true);
    m_outputPathEntry->setText(QDir::homePath() + "/SnapWrapDZ_output");
    outRow->addWidget(lblOut);
    outRow->addWidget(m_outputPathEntry, 1);
    m_browseOutputBtn = new QPushButton("...", this); m_browseOutputBtn->setFixedWidth(35);
    connect(m_browseOutputBtn, &QPushButton::clicked, this, &MainWindow::onBrowseOutput);
    outRow->addWidget(m_browseOutputBtn);
    sl->addLayout(outRow);
    mainL->addWidget(m_statusGroup);

    // ===================== LOGS =====================
    m_logsGroup = new QGroupBox(this);
    QVBoxLayout *ll = new QVBoxLayout(m_logsGroup);
    QHBoxLayout *llHdr = new QHBoxLayout();
    QLabel *lblLogLevel = new QLabel(t("log_level"), this); lblLogLevel->setProperty("trKey", "log_level"); llHdr->addWidget(lblLogLevel);
    m_logLevelCombo = new QComboBox(this);
    m_logLevelCombo->addItems({t("log_all"), t("log_info"), t("log_warn"), t("log_error")});
    m_logLevelCombo->setFixedWidth(100);
    connect(m_logLevelCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterLog);
    llHdr->addWidget(m_logLevelCombo);
    llHdr->addSpacing(10);
    m_logFilterEdit = new QLineEdit(this); m_logFilterEdit->setFixedWidth(160);
    m_logFilterEdit->setPlaceholderText(t("filter_log"));
    m_filterTimer = new QTimer(this); m_filterTimer->setSingleShot(true);
    connect(m_logFilterEdit, &QLineEdit::textChanged, this, [this]() {
        m_filterTimer->start(300);
    });
    connect(m_filterTimer, &QTimer::timeout, this, [this]() {
        onFilterTextChanged(m_logFilterEdit->text());
    });
    llHdr->addWidget(m_logFilterEdit);
    llHdr->addStretch();
    ll->addLayout(llHdr);
    m_logText = new QPlainTextEdit(this);
    m_logText->setReadOnly(true);
    m_logText->setFont(QFont("Monospace", 9));
    m_logText->setStyleSheet(
        "QPlainTextEdit{"
        "  background:#f8f9fa; color:#2c3e50;"
        "  border:1px solid #ddd; border-radius:6px;"
        "  padding:8px;"
        "  selection-background-color:#cce5ff;"
        "}"
    );
    m_logText->setMinimumHeight(80);
    ll->addWidget(m_logText);

    // Log utility buttons row
    QHBoxLayout *logBtns = new QHBoxLayout();
    m_downloadBtn = new QPushButton(t("download_tools"), this);
    connect(m_downloadBtn, &QPushButton::clicked, this, &MainWindow::onDownloadTools);
    logBtns->addWidget(m_downloadBtn);
    m_copyLogsBtn = new QPushButton(t("copy_logs"), this);
    connect(m_copyLogsBtn, &QPushButton::clicked, this, &MainWindow::onCopyLogs);
    logBtns->addWidget(m_copyLogsBtn);
    m_cleanBtn = new QPushButton(t("clean_project"), this);
    connect(m_cleanBtn, &QPushButton::clicked, this, &MainWindow::onCleanProject);
    logBtns->addWidget(m_cleanBtn);
    m_openOutputBtn = new QPushButton(t("open_output"), this);
    connect(m_openOutputBtn, &QPushButton::clicked, this, &MainWindow::onOpenOutput);
    logBtns->addWidget(m_openOutputBtn);
    m_clearFieldsBtn = new QPushButton(t("clear_fields"), this);
    connect(m_clearFieldsBtn, &QPushButton::clicked, this, &MainWindow::onClearAllFields);
    logBtns->addWidget(m_clearFieldsBtn);
    m_clearLogBtn = new QPushButton(t("clear_log"), this);
    connect(m_clearLogBtn, &QPushButton::clicked, this, [this]() {
        m_logText->clear();
        m_logHistory.clear();
        log(msg("🗑️ تم مسح السجل", "🗑️ Log cleared"));
    });
    logBtns->addWidget(m_clearLogBtn);
    logBtns->addStretch();
    ll->addLayout(logBtns);
    mainL->addWidget(m_logsGroup, 2);

    setAcceptDrops(true);

    // Connect builder signals to UI (queued to main thread)
    connect(m_builder, &Builder::logMessage, this, [this](const QString &msg) {
        log(msg);
    }, Qt::QueuedConnection);
    connect(m_builder, &Builder::progressChanged, this, [this](int value) {
        m_progress->setValue(value);
        m_progressLabel->setText(QString("%1%").arg(value));
        if (m_buildTimer.isValid() && m_buildTimer.elapsed() > 1000) {
            int elapsed = m_buildTimer.elapsed();
            if (value > 0) {
                int remaining = (100 - value) * elapsed / value;
                int sec = remaining / 1000;
                m_progressEta->setText(msg(QString("≈%1ث").arg(sec), QString("≈%1s").arg(sec)));
            }
        }
    }, Qt::QueuedConnection);
    connect(m_builder, &Builder::finished, this, [this](bool success, const QString &message) {
        m_progress->setValue(success ? 100 : m_progress->value());
        m_progressEta->setText(msg("انتهت", "Done"));
        showNotification(success ? t("success") : t("error"), message);
        log(success ? (msg("✅ ", "✅ ") + message) : (msg("❌ ", "❌ ") + message));
        if (!success) {
            if (message.contains("غير مثبت") || message.contains("not installed") ||
                message.contains("غير موجود") || message.contains("not found"))
                QMessageBox::warning(const_cast<MainWindow*>(this), t("error"), message);
        }
    }, Qt::QueuedConnection);

    // Keyboard shortcuts
    m_shortcutSave = new QShortcut(QKeySequence::Save, this);
    connect(m_shortcutSave, &QShortcut::activated, this, &MainWindow::onSaveProject);
    m_shortcutOpen = new QShortcut(QKeySequence::Open, this);
    connect(m_shortcutOpen, &QShortcut::activated, this, &MainWindow::onLoadProject);
    m_shortcutBuild = new QShortcut(QKeySequence(Qt::Key_F5), this);
    connect(m_shortcutBuild, &QShortcut::activated, this, &MainWindow::onBuildExecutable);
}

void MainWindow::applyLanguage() {
    auto &trs = Translations::instance();
    setWindowTitle(trs.get("title"));
    for (auto *lbl : findChildren<QLabel*>())
        if (!lbl->property("trKey").toString().isEmpty())
            lbl->setText(trs.get(lbl->property("trKey").toString()));
    for (auto *grp : findChildren<QGroupBox*>())
        if (!grp->property("trKey").toString().isEmpty())
            grp->setTitle(trs.get(grp->property("trKey").toString()));
    for (auto *m : {m_menuFile, m_menuBuild, m_menuTools, m_menuHelp}) {
        if (!m) continue;
        m->setTitle(trs.get(m == m_menuFile ? "menu_file" :
                            m == m_menuBuild ? "menu_build" :
                            m == m_menuTools ? "menu_tools" : "menu_help"));
        for (auto *a : m->actions()) {
            QString k = a->data().toString();
            if (!k.isEmpty()) a->setText(trs.get(k));
        }
    }
    m_logLevelCombo->setItemText(0, t("log_all"));
    m_logLevelCombo->setItemText(1, t("log_info"));
    m_logLevelCombo->setItemText(2, t("log_warn"));
    m_logLevelCombo->setItemText(3, t("log_error"));
    m_logFilterEdit->setPlaceholderText(t("filter_log"));
    m_buildBtn->setText(trs.get("build_executable"));
    m_actionBtn->setText(t("build_and_package"));
    m_projectGroup->setTitle(trs.get("project_settings"));
    m_advancedGroup->setTitle(trs.get("advanced_settings"));
    m_devNameLabel->setText(trs.get("dev_name"));
    m_emailLabel->setText(trs.get("dev_email"));
    m_websiteLabel->setText(trs.get("dev_website"));
    m_operationsGroup->setTitle(trs.get("control_panel"));
    m_statusGroup->setTitle(trs.get("system_status"));
    m_logsGroup->setTitle(trs.get("build_logs"));
    if (m_iconPath.isEmpty()) m_iconEntry->setText(trs.get("no_icon"));
    if (m_exePath.isEmpty()) { m_exeEntry->setText(trs.get("exe_not_selected")); }
    updateActionBtnText();
    if (m_darkAction) m_darkAction->setText(t("menu_dark_mode"));
    if (m_dockerCheck) m_dockerCheck->setText(t("docker_build"));
    if (m_clearFieldsBtn) m_clearFieldsBtn->setText(t("clear_fields"));
    if (m_clearLogBtn) m_clearLogBtn->setText(t("clear_log"));
    if (m_downloadBtn) m_downloadBtn->setText(t("download_tools"));
    if (m_copyLogsBtn) m_copyLogsBtn->setText(t("copy_logs"));
    if (m_cleanBtn) m_cleanBtn->setText(t("clean_project"));
    if (m_openOutputBtn) m_openOutputBtn->setText(t("open_output"));
    if (m_logLevelCombo) {
        int idx = m_logLevelCombo->currentIndex();
        m_logLevelCombo->clear();
        m_logLevelCombo->addItems({t("log_all"), t("log_info"), t("log_warn"), t("log_error")});
        m_logLevelCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    }
    if (m_themeCombo) {
        m_themeCombo->setItemText(0, t("theme_dark"));
        m_themeCombo->setItemText(1, t("theme_light"));
    }
}

void MainWindow::applyTheme() {
    if (m_darkMode) {
        QPalette p;
        p.setColor(QPalette::Window, QColor(30, 30, 30));
        p.setColor(QPalette::WindowText, QColor(220, 220, 220));
        p.setColor(QPalette::Base, QColor(42, 42, 42));
        p.setColor(QPalette::AlternateBase, QColor(50, 50, 50));
        p.setColor(QPalette::ToolTipBase, QColor(50, 50, 50));
        p.setColor(QPalette::ToolTipText, QColor(220, 220, 220));
        p.setColor(QPalette::Text, QColor(220, 220, 220));
        p.setColor(QPalette::Button, QColor(50, 50, 50));
        p.setColor(QPalette::ButtonText, QColor(220, 220, 220));
        p.setColor(QPalette::BrightText, Qt::red);
        p.setColor(QPalette::Link, QColor(100, 150, 255));
        p.setColor(QPalette::Highlight, QColor(80, 120, 200));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));
        qApp->setPalette(p);
        qApp->setStyle(QStyleFactory::create("Fusion"));
        m_logText->setStyleSheet(
            "QPlainTextEdit{"
            "  background:#2a2a2a; color:#dcdcdc;"
            "  border:1px solid #555; border-radius:6px;"
            "  padding:8px;"
            "  selection-background-color:#3a5a8a;"
            "}"
        );
        m_iconEntry->setStyleSheet("QLineEdit{color:white;background:#3a3a3a;}");
        m_exeEntry->setStyleSheet("QLineEdit{color:white;background:#3a3a3a;}");
        m_devNameEntry->setStyleSheet("QLineEdit{color:white;background:#3a3a3a;}");
        m_emailEntry->setStyleSheet("QLineEdit{color:white;background:#3a3a3a;}");
        m_websiteEntry->setStyleSheet("QLineEdit{color:white;background:#3a3a3a;}");
        m_gpgKeyEntry->setStyleSheet("QLineEdit{color:white;background:#3a3a3a;}");
        m_formatCombo->setStyleSheet("QComboBox{color:white;background:#3a3a3a;}");
        m_darkAction->setChecked(true);
        if (m_themeCombo) m_themeCombo->setCurrentIndex(0);
    } else {
        qApp->setPalette(QStyleFactory::create("Fusion")->standardPalette());
        qApp->setStyle(QStyleFactory::create("Fusion"));
        m_logText->setStyleSheet(
            "QPlainTextEdit{"
            "  background:#f8f9fa; color:#2c3e50;"
            "  border:1px solid #ddd; border-radius:6px;"
            "  padding:8px;"
            "  selection-background-color:#cce5ff;"
            "}"
        );
        m_iconEntry->setStyleSheet("QLineEdit{color:gray;background:white;}");
        m_exeEntry->setStyleSheet("QLineEdit{color:gray;background:white;}");
        m_devNameEntry->setStyleSheet("");
        m_emailEntry->setStyleSheet("");
        m_websiteEntry->setStyleSheet("");
        m_gpgKeyEntry->setStyleSheet("");
        m_formatCombo->setStyleSheet("");
        m_darkAction->setChecked(false);
        if (m_themeCombo) m_themeCombo->setCurrentIndex(1);
    }
}

void MainWindow::updateActionBtnText() {
    m_actionBtn->setText(t("build_and_package"));
}

void MainWindow::initSettings() {
    m_nameEntry->setText(m_settings->get("app_name", "myapp"));
    m_appIdEntry->setText(m_settings->get("app_id", "com.example.myapp"));
    m_versionEntry->setText(m_settings->get("version", "1.0.0"));
    m_descEntry->setText(m_settings->get("description", ""));
    m_dateEntry->setText(m_settings->get("release_date", QDate::currentDate().toString("yyyy-MM-dd")));
    m_devNameEntry->setText(m_settings->get("dev_name", ""));
    m_emailEntry->setText(m_settings->get("dev_email", ""));
    m_websiteEntry->setText(m_settings->get("dev_website", ""));
    QString pt = m_settings->get("project_type", "cpp");
    int idx = m_typeCombo->findText(pt);
    if (idx >= 0) m_typeCombo->setCurrentIndex(idx);
    QString fmt = m_settings->get("output_format", "AppImage");
    idx = m_formatCombo->findText(fmt);
    if (idx >= 0) m_formatCombo->setCurrentIndex(idx);
    m_currentProjectDir = m_settings->get("project_dir", "");
    if (!m_currentProjectDir.isEmpty()) m_projectEntry->setText(m_currentProjectDir);
    m_exePath = m_settings->get("exe_path", "");
    if (!m_exePath.isEmpty()) { m_exeEntry->setText(m_exePath); }
    QString outPath = m_settings->get("output_path", "");
    if (!outPath.isEmpty()) m_outputPathEntry->setText(outPath);
    m_darkMode = (m_settings->get("dark_mode", "0") == "1");
    if (m_darkAction) m_darkAction->setChecked(m_darkMode);
    QString cat = m_settings->get("menu_category", "Utility");
    idx = m_categoryCombo->findText(cat);
    if (idx >= 0) m_categoryCombo->setCurrentIndex(idx);
    QString gpg = m_settings->get("gpg_key", "");
    m_gpgKeyEntry->setText(gpg);
    m_builder->setGpgKey(gpg);
}

void MainWindow::saveSettings() {
    m_settings->set("app_name", m_nameEntry->text());
    m_settings->set("app_id", m_appIdEntry->text());
    m_settings->set("project_type", m_typeCombo->currentText());
    m_settings->set("output_format", m_formatCombo->currentText());
    m_settings->set("language", m_language);
    m_settings->set("version", m_versionEntry->text());
    m_settings->set("description", m_descEntry->text());
    m_settings->set("release_date", m_dateEntry->text());
    m_settings->set("dev_name", m_devNameEntry->text());
    m_settings->set("dev_email", m_emailEntry->text());
    m_settings->set("dev_website", m_websiteEntry->text());
    m_settings->set("project_dir", m_currentProjectDir);
    m_settings->set("exe_path", m_exePath);
    m_settings->set("output_path", m_outputPathEntry->text());
    m_settings->set("dark_mode", m_darkMode ? "1" : "0");
    m_settings->set("menu_category", m_categoryCombo->currentText());
    m_settings->set("gpg_key", m_gpgKeyEntry->text().trimmed());
    m_settings->save();
}

QString MainWindow::msg(const QString &ar, const QString &en) const {
    return m_language == "en" ? en : ar;
}

bool MainWindow::validateInputs() {
    if (m_currentProjectDir.isEmpty()) {
        QMessageBox::warning(this, t("error"), msg("اختر المشروع أولاً", "Select the project first"));
        return false;
    }
    if (m_nameEntry->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, t("error"), msg("أدخل اسم التطبيق", "Enter the app name"));
        return false;
    }
    return true;
}

void MainWindow::log(const QString &msg, int level) {
    if (level < m_logLevel) return;
    m_logHistory.append(msg);
    m_logText->appendPlainText(msg);
    m_logText->ensureCursorVisible();
}

QString MainWindow::appRoot() const {
    return QCoreApplication::applicationDirPath();
}

void MainWindow::setControlsEnabled(bool enabled) {
    m_buildBtn->setEnabled(enabled);
    m_actionBtn->setEnabled(enabled);
    m_cancelBtn->setEnabled(!enabled);
}

void MainWindow::runBuilder(std::function<void()> task) {
    if (m_workerThread) { log(msg("عملية قيد التشغيل", "Operation in progress")); return; }
    setControlsEnabled(false);
    m_progress->setValue(0);
    m_progressLabel->setText("0%");
    m_progressEta->clear();
    m_buildTimer.restart();
    log(msg("⏳ بدء العملية...", "⏳ Starting operation..."));
    m_workerThread = QThread::create([this, task]() {
        task();
    });
    connect(m_workerThread, &QThread::finished, this, [this]() {
        setControlsEnabled(true);
        m_progressEta->setText(msg("انتهت", "Done"));
        if (m_workerThread) {
            m_workerThread->deleteLater();
            m_workerThread = nullptr;
        }
    });
    m_workerThread->start();
}

void MainWindow::showNotification(const QString &title, const QString &msg) {
    if (m_tray && m_tray->supportsMessages())
        m_tray->showMessage(title, msg, QSystemTrayIcon::Information, 5000);
}

void MainWindow::checkToolVersions() {
    log(msg("فحص إصدارات الأدوات...", "Checking tool versions..."));
    QStringList tools = {"appimagetool", "linuxdeploy", "cmake", "g++", "go", "python3"};
    for (const auto &t : tools) {
        QString p = QStandardPaths::findExecutable(t);
        if (p.isEmpty()) continue;
        QProcess proc;
        proc.start(t, {"--version"});
        if (proc.waitForFinished(3000)) {
            QString ver = QString::fromUtf8(proc.readAllStandardOutput()).split('\n').first().trimmed();
            log(QString("  %1: %2").arg(t, ver));
        }
    }
}

void MainWindow::onSaveProject() {
    QString path = QFileDialog::getSaveFileName(this, t("menu_save_project"), m_lastProjectFile, "SnapWrapDZ (*.snapwrapdz)");
    if (path.isEmpty()) return;
    m_lastProjectFile = path;
    QJsonObject obj;
    obj["app_name"] = m_nameEntry->text();
    obj["app_id"] = m_appIdEntry->text();
    obj["project_type"] = m_typeCombo->currentText();
    obj["output_format"] = m_formatCombo->currentText();
    obj["project_dir"] = m_currentProjectDir;
    obj["version"] = m_versionEntry->text();
    obj["description"] = m_descEntry->text();
    obj["release_date"] = m_dateEntry->text();
    obj["dev_name"] = m_devNameEntry->text();
    obj["dev_email"] = m_emailEntry->text();
    obj["dev_website"] = m_websiteEntry->text();
    obj["icon_path"] = m_iconPath;
    obj["exe_path"] = m_exePath;
    obj["menu_category"] = m_categoryCombo->currentText();
    QFile f(path);
    if (f.open(QIODevice::WriteOnly))
        f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    log(msg("تم حفظ المشروع: ", "Project saved: ") + path);
}

void MainWindow::onLoadProject() {
    QString path = QFileDialog::getOpenFileName(this, t("menu_open_project"), "", "SnapWrapDZ (*.snapwrapdz)");
    if (path.isEmpty()) return;
    m_lastProjectFile = path;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return;
    QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
    m_nameEntry->setText(obj["app_name"].toString());
    m_appIdEntry->setText(obj["app_id"].toString());
    m_currentProjectDir = obj["project_dir"].toString();
    m_projectEntry->setText(m_currentProjectDir);
    m_versionEntry->setText(obj["version"].toString());
    m_descEntry->setText(obj["description"].toString());
    m_dateEntry->setText(obj["release_date"].toString());
    m_devNameEntry->setText(obj["dev_name"].toString());
    m_emailEntry->setText(obj["dev_email"].toString());
    m_websiteEntry->setText(obj["dev_website"].toString());
    m_iconPath = obj["icon_path"].toString();
    if (!m_iconPath.isEmpty()) m_iconEntry->setText(m_iconPath);
    m_exePath = obj["exe_path"].toString();
    if (!m_exePath.isEmpty()) m_exeEntry->setText(m_exePath);
    int idx = m_typeCombo->findText(obj["project_type"].toString());
    if (idx >= 0) m_typeCombo->setCurrentIndex(idx);
    idx = m_formatCombo->findText(obj["output_format"].toString());
    if (idx >= 0) m_formatCombo->setCurrentIndex(idx);
    QString cat = obj["menu_category"].toString();
    if (!cat.isEmpty()) {
        idx = m_categoryCombo->findText(cat);
        if (idx >= 0) m_categoryCombo->setCurrentIndex(idx);
    }
    saveSettings();
    log(msg("تم تحميل المشروع: ", "Project loaded: ") + path);
}

void MainWindow::onFilterLog() {
    m_logLevel = m_logLevelCombo->currentIndex();
}

void MainWindow::onFilterTextChanged(const QString &text) {
    m_logText->clear();
    if (text.isEmpty()) {
        for (const auto &line : m_logHistory)
            m_logText->appendPlainText(line);
    } else {
        for (const auto &line : m_logHistory) {
            if (line.contains(text, Qt::CaseInsensitive))
                m_logText->appendPlainText(line);
        }
    }
}

void MainWindow::onBrowseOutput() {
    QString dir = QFileDialog::getExistingDirectory(this, t("select_output_dir"), m_outputPathEntry->text());
    if (!dir.isEmpty()) {
        m_outputPathEntry->setText(dir);
        saveSettings();
    }
}

void MainWindow::onPreviewDescription() {
    QString desc = m_descEntry->text().trimmed();
    if (desc.isEmpty()) {
        QMessageBox::information(this, t("preview_desc"), t("no_description"));
        return;
    }
    QString html = "<h3>" + m_nameEntry->text() + " " + m_versionEntry->text() + "</h3>"
                   "<hr><p>" + desc + "</p>"
                   "<hr><small>" + t("deb_preview_note") + "</small>";
    QMessageBox mb(this);
    mb.setWindowTitle(t("preview_desc"));
    mb.setTextFormat(Qt::RichText);
    mb.setText(html);
    mb.setIcon(QMessageBox::Information);
    mb.exec();
}

void MainWindow::onClearAllFields() {
    m_nameEntry->clear();
    m_appIdEntry->clear();
    m_versionEntry->setText("1.0.0");
    m_dateEntry->setText(QDate::currentDate().toString("yyyy-MM-dd"));
    m_descEntry->clear();
    m_devNameEntry->clear();
    m_emailEntry->clear();
    m_websiteEntry->clear();
    m_currentProjectDir.clear();
    m_projectEntry->clear();
    m_iconPath.clear();
    m_iconEntry->setText(t("no_icon"));
    m_iconPreview->clear();
    m_exePath.clear();
    m_exeEntry->setText(t("exe_not_selected"));
    m_outputPathEntry->setText(QDir::homePath() + "/SnapWrapDZ_output");
    m_categoryCombo->setCurrentIndex(m_categoryCombo->findText("Utility"));
    m_gpgKeyEntry->clear();
    m_builder->setGpgKey("");
    m_progress->setValue(0);
    m_progressLabel->setText("0%");
    m_progressEta->clear();
    m_logText->clear();
    m_logHistory.clear();
    saveSettings();
    log(msg("تم مسح جميع الحقول", "All fields cleared"));
}

// =====================================================
// SLOTS
// =====================================================

void MainWindow::onSwitchLanguage() {
    m_language = (m_language == "ar") ? "en" : "ar";
    Translations::instance().setLanguage(m_language);
    m_builder->setLanguage(m_language);
    applyLanguage();
    applyTheme();
    saveSettings();
    // Force RTL/LTR layout refresh
    QApplication::setLayoutDirection(m_language == "ar" ? Qt::RightToLeft : Qt::LeftToRight);
    for (auto *w : findChildren<QWidget*>()) {
        if (w->layout()) w->layout()->invalidate();
    }
    updateGeometry();
}

void MainWindow::onToggleTheme() {
    m_darkMode = !m_darkMode;
    applyTheme();
    saveSettings();
}

void MainWindow::onTypeChanged(int) { saveSettings(); }

void MainWindow::onBrowseProject() {
    QString pt = m_typeCombo->currentText();
    if (pt == "python") {
        QString f = QFileDialog::getOpenFileName(this, t("python_file"), QString(), "Python (*.py);;All (*)");
        if (!f.isEmpty()) { m_currentProjectDir = QFileInfo(f).absolutePath(); m_projectEntry->setText(f); }
    } else if (pt == "go") {
        QString f = QFileDialog::getOpenFileName(this, t("executable_file"), QString(), "Go (*.go);;All (*)");
        if (!f.isEmpty()) { m_currentProjectDir = QFileInfo(f).absolutePath(); m_projectEntry->setText(f); }
    } else {
        QString d = QFileDialog::getExistingDirectory(this, t("project_folder"));
        if (!d.isEmpty()) { m_currentProjectDir = d; m_projectEntry->setText(d); }
    }
    saveSettings();
}

void MainWindow::onBrowseIcon() {
    QString f = QFileDialog::getOpenFileName(this, t("select_icon"), QString(), "Images (*.png *.jpg *.ico *.svg);;All (*)");
    if (!f.isEmpty()) {
        m_iconPath = f; m_iconEntry->setText(f);
        QPixmap pix(f);
        if (!pix.isNull()) m_iconPreview->setPixmap(pix.scaled(32, 32, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void MainWindow::onClearIcon() {
    m_iconPath.clear();
    m_iconEntry->setText(Translations::instance().get("no_icon"));
    m_iconPreview->clear();
}

void MainWindow::onBrowseExe() {
    QString f = QFileDialog::getOpenFileName(this, msg("اختر الملف التنفيذي", "Select executable"), QString(), "All (*)");
    if (!f.isEmpty()) { m_exePath = f; m_exeEntry->setText(f); }
    saveSettings();
}

void MainWindow::onClearExe() {
    m_exePath.clear();
    m_exeEntry->setText(t("exe_not_selected"));
    saveSettings();
}

void MainWindow::onDownloadTools() {
    if (m_toolsAvailable) { QMessageBox::information(this, t("info"), t("tools_already_exist")); return; }
    runBuilder([this]() {
        m_builder->downloadTools();
        QStringList missingTools = m_builder->checkTools();
        m_toolsAvailable = missingTools.isEmpty();
        QMetaObject::invokeMethod(this, [this]() {
            if (m_toolsAvailable) {
                log(msg("✅ الأدوات جاهزة", "✅ Tools ready"));
                showNotification(t("info"), msg("✅ الأدوات جاهزة للاستخدام", "✅ Tools are ready"));
            } else {
                log(msg("❌ فشل تحميل الأدوات", "❌ Failed to download tools"));
            }
        }, Qt::QueuedConnection);
    });
}

void MainWindow::onBuildExecutable() {
    if (!validateInputs()) return;
    saveSettings();
    QString pt = m_typeCombo->currentText();
    QString pp = m_projectEntry->text();
    if (pt == "python" && !m_dockerCheck->isChecked()) {
        QString f = QFileDialog::getOpenFileName(this, t("select_python_file"),
            m_currentProjectDir, "Python (*.py);;All (*)");
        if (f.isEmpty()) return;
        pp = f;
        // Detect imports and suggest libraries
        QStringList detected = m_builder->detectImports(pp);
        QStringList selected = suggestLibrariesDialog(detected);
        if (!selected.isEmpty()) m_builder->setPreApprovedImports(selected);
    }
    QString projectDir = m_currentProjectDir;
    QString name = m_nameEntry->text();
    if (m_dockerCheck->isChecked()) {
        runBuilder([this, pt, pp, projectDir, name]() {
            m_builder->buildWithDocker(projectDir, name, pt, pp);
        });
    } else {
        runBuilder([this, pt, pp, projectDir, name]() {
            m_builder->buildExecutableOnly(pt, projectDir, name, pp);
        });
    }
}

void MainWindow::onPackageApp() {
    if (m_nameEntry->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, t("error"), msg("أدخل اسم التطبيق", "Enter the app name"));
        return;
    }
    saveSettings();
    QString fmt = m_formatCombo->currentText();
    // Check required tools for selected format
    QString tool;
    QString installCmd;
    if (fmt == ".deb") {
        tool = "dpkg-deb";
        installCmd = msg("sudo apt install dpkg-dev  (أو sudo dnf install dpkg-devel)",
                         "sudo apt install dpkg-dev  (or sudo dnf install dpkg-devel)");
    } else if (fmt == ".rpm") {
        tool = "rpmbuild";
        installCmd = msg("sudo apt install rpm  (أو sudo dnf install rpm-build)",
                         "sudo apt install rpm  (or sudo dnf install rpm-build)");
    } else if (fmt == ".pkg.tar.zst") {
        if (QStandardPaths::findExecutable("fakeroot").isEmpty()) {
            tool = "fakeroot";
            installCmd = msg("sudo apt install fakeroot  (أو sudo pacman -S fakeroot)",
                             "sudo apt install fakeroot  (or sudo pacman -S fakeroot)");
        }
    }
    if (!tool.isEmpty() && QStandardPaths::findExecutable(tool).isEmpty()) {
        QString m = msg("⚠️ الأداة " + tool + " غير مثبتة.\nقم بتثبيتها بأمر:\n  " + installCmd,
                       "⚠️ " + tool + " is not installed.\nInstall it with:\n  " + installCmd);
        QMessageBox::warning(this, t("error"), m);
        log(m);
        return;
    }
    bool useDocker = m_dockerCheck && m_dockerCheck->isChecked();
    QString pt = m_typeCombo->currentText();
    QString exe = m_exePath;
    QString projectDir = m_currentProjectDir;
    QString name = m_nameEntry->text();
    QString iconPath = m_iconPath;
    QString root = appRoot();
    QString mainFile = m_projectEntry->text();
    QString version = m_versionEntry->text();
    QString desc = m_descEntry->text();
    QString devName = m_devNameEntry->text();
    QString email = m_emailEntry->text();
    QString website = m_websiteEntry->text();

    QString category = m_categoryCombo->currentText();

    if (useDocker) {
        runBuilder([this, fmt, pt, projectDir, name, iconPath, root, mainFile, version, desc, devName, email, website, category]() {
            m_builder->packageAppOnly(fmt, pt, projectDir, name, "",
                                       iconPath, root, mainFile,
                                       version, desc, devName, email, website, "", category);
        });
        return;
    }

    if (exe.isEmpty() || !QFile::exists(exe)) {
        QMessageBox::warning(this, t("warning"),
            msg("الملف التنفيذي غير موجود. قم ببناء المشروع أولاً.", "Executable not found. Build the project first."));
        return;
    }

    QString savePath = m_outputPathEntry->text() + "/" + name + "_" + version;
    if (fmt == "AppImage") savePath += ".AppImage";
    else if (fmt == ".deb") savePath += ".deb";
    else if (fmt == ".rpm") savePath += ".rpm";
    else if (fmt == ".pkg.tar.zst") savePath += ".pkg.tar.zst";
    else savePath += ".exe";

    runBuilder([this, fmt, pt, exe, projectDir, name, iconPath, root, mainFile, version, desc, devName, email, website, savePath, category]() {
        m_builder->packageAppOnly(fmt, pt, projectDir, name, exe,
                                   iconPath, root, mainFile,
                                   version, desc, devName, email, website, savePath, category);
    });
}

void MainWindow::onBuildAndPackage() {
    if (m_nameEntry->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, t("error"), msg("أدخل اسم التطبيق", "Enter the app name"));
        return;
    }
    saveSettings();
    QString pt = m_typeCombo->currentText();
    QString pp = m_projectEntry->text();
    QString fmt = m_formatCombo->currentText();
    QString projectDir = m_currentProjectDir;
    QString name = m_nameEntry->text();
    QString iconPath = m_iconPath;
    QString root = appRoot();
    QString version = m_versionEntry->text();
    QString desc = m_descEntry->text();
    QString devName = m_devNameEntry->text();
    QString email = m_emailEntry->text();
    QString website = m_websiteEntry->text();
    QString exePath = m_exePath;
    QString category = m_categoryCombo->currentText();

    // Suggest libraries for Python
    if (pt == "python" && !pp.isEmpty() && QFile::exists(pp)) {
        QStringList detected = m_builder->detectImports(pp);
        QStringList selected = suggestLibrariesDialog(detected);
        if (!selected.isEmpty())
            m_builder->setPreApprovedImports(selected);
    }

    if (!exePath.isEmpty() && QFile::exists(exePath)) {
        // Exe exists — package only
        QString savePath = m_outputPathEntry->text() + "/" + name + "_" + version;
        if (fmt == "AppImage") savePath += ".AppImage";
        else if (fmt == ".deb") savePath += ".deb";
        else if (fmt == ".rpm") savePath += ".rpm";
        else if (fmt == ".pkg.tar.zst") savePath += ".pkg.tar.zst";
        else savePath += ".exe";
        runBuilder([this, fmt, pt, projectDir, name, iconPath, root, pp, version, desc, devName, email, website, exePath, savePath, category]() {
            m_builder->packageAppOnly(fmt, pt, projectDir, name, exePath,
                                       iconPath, root, pp,
                                       version, desc, devName, email, website, savePath, category);
        });
    } else {
        // No exe — need to build first
        if (projectDir.isEmpty()) {
            QMessageBox::warning(this, t("warning"),
                msg("اختر مجلد المشروع أولاً لبناء التطبيق", "Select the project directory first to build"));
            return;
        }
        runBuilder([this, pt, pp, fmt, projectDir, name, iconPath, root, version, desc, devName, email, website, category]() {
            m_builder->buildAndPackage(pt, projectDir, name, pp,
                                        iconPath, root, fmt,
                                        version, desc, devName, email, website);
        });
    }
}

void MainWindow::onCleanProject() {
    if (m_currentProjectDir.isEmpty()) { log(msg("لا يوجد مشروع للتنظيف", "No project to clean")); return; }
    QDir dir(m_currentProjectDir);
    QStringList dirs = {"build", "dist", "__pycache__"};
    QString to_remove;
    for (const auto &d : dirs) { if (dir.exists(d)) to_remove += d + " "; }
    if (to_remove.isEmpty()) { log(msg("نظيف بالفعل", "Already clean")); return; }
    log(msg("جارٍ التنظيف...", "Cleaning..."));
    for (const auto &d : dirs) {
        QString p = m_currentProjectDir + "/" + d;
        if (QFile::exists(p)) {
            QDir(p).removeRecursively();
            log(msg("تم حذف: ", "Removed: ") + p);
        }
    }
    log(msg("✅ تم التنظيف", "✅ Cleaned"));
    showNotification(t("success"), msg("✅ تم تنظيف المشروع", "✅ Project cleaned"));
}

void MainWindow::onOpenOutput() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_outputPathEntry->text()));
}

void MainWindow::onCopyLogs() {
    QApplication::clipboard()->setText(m_logText->toPlainText());
    log(msg("تم النسخ", "Copied"));
}

void MainWindow::dragEnterEvent(QDragEnterEvent *e) {
    if (e->mimeData()->hasUrls()) e->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent *e) {
    auto urls = e->mimeData()->urls();
    if (urls.isEmpty()) return;
    QString path = urls.first().toLocalFile();
    if (QFileInfo(path).isDir()) {
        m_currentProjectDir = path;
        m_projectEntry->setText(path);
        saveSettings();
    } else if (path.endsWith(".snapwrapdz")) {
        onLoadProject();
    } else {
        // Handle source files: set project to parent dir, detect type from extension
        m_currentProjectDir = QFileInfo(path).absolutePath();
        m_projectEntry->setText(m_currentProjectDir);
        QString ext = QFileInfo(path).suffix().toLower();
        if (ext == "py") m_typeCombo->setCurrentText("python");
        else if (ext == "cpp" || ext == "cxx" || ext == "cc" || ext == "c") m_typeCombo->setCurrentText("cpp");
        else if (ext == "go") m_typeCombo->setCurrentText("go");
        saveSettings();
    }
}

QStringList MainWindow::suggestLibrariesDialog(const QStringList &detected) {
    if (detected.isEmpty()) return {};
    QDialog dlg(this);
    dlg.setWindowTitle(t("suggest_libs_title"));
    QVBoxLayout *lay = new QVBoxLayout(&dlg);
    QLabel *lbl = new QLabel(t("suggest_libs_msg"), &dlg);
    lay->addWidget(lbl);
    QListWidget *list = new QListWidget(&dlg);
    for (const auto &lib : detected) {
        auto *item = new QListWidgetItem(lib, list);
        item->setCheckState(Qt::Checked);
    }
    lay->addWidget(list);
    QDialogButtonBox *btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    btnBox->button(QDialogButtonBox::Ok)->setText(t("install_selected"));
    btnBox->button(QDialogButtonBox::Cancel)->setText(t("skip_install"));
    connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addWidget(btnBox);
    if (dlg.exec() != QDialog::Accepted) return {};
    QStringList selected;
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->checkState() == Qt::Checked)
            selected << list->item(i)->text();
    return selected;
}

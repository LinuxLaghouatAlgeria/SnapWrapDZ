#include "builder.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QThread>
#include <QDateTime>
#include <QDirIterator>
#include <QRegularExpression>
#include <QDebug>
#include <QPair>
#include <QCoreApplication>
#include <QImage>
#include <QTextStream>

// ====== Helper ======

Builder::Builder(const QString &appRoot, QObject *parent)
    : QObject(parent), m_appRoot(appRoot) {}

QString Builder::lstr(const QString &ar, const QString &en) const {
    return m_language == "en" ? en : ar;
}

void Builder::log(const QString &msg) {
    QString ts = QDateTime::currentDateTime().toString("HH:mm:ss");
    emit logMessage(QString("[%1] %2").arg(ts, msg));
    QFile f(m_appRoot + "/builder_log.txt");
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        f.write(QString("[%1] %2\n").arg(ts, msg).toUtf8());
        f.close();
    }
}

void Builder::setProgress(int v) { emit progressChanged(v); }
void Builder::cancel() { m_cancelled = true; }

QString Builder::findTool(const QString &name) const {
    QString p = QStandardPaths::findExecutable(name);
    if (!p.isEmpty()) return p;
    QString local = QDir::homePath() + "/.local/bin/" + name;
    if (QFile::exists(local)) return local;
    QStringList paths = {
        m_appRoot + "/tools/" + name,
        QDir(m_appRoot).absolutePath() + "/../tools/" + name,
        QCoreApplication::applicationDirPath() + "/../tools/" + name,
    };
    for (const auto &path : paths) {
        if (QFile::exists(path)) return QFileInfo(path).absoluteFilePath();
    }
    return {};
}

void Builder::runCommand(const QStringList &cmd, const QString &cwd) {
    if (m_cancelled) throw QString("cancelled");
    QProcess proc;
    if (!cwd.isEmpty()) proc.setWorkingDirectory(cwd);
    proc.setProcessChannelMode(QProcess::MergedChannels);
    proc.start(cmd.first(), cmd.mid(1));
    if (!proc.waitForStarted())
        throw QString(lstr("فشل تشغيل: ", "Failed to run: ") + cmd.join(" "));
    while (proc.waitForReadyRead(500) || proc.state() == QProcess::Running) {
        if (m_cancelled) { proc.kill(); throw QString("cancelled"); }
        QString out = QString::fromUtf8(proc.readAllStandardOutput());
        if (!out.trimmed().isEmpty()) log(out.trimmed());
    }
    proc.waitForFinished(3000);
    QString out = QString::fromUtf8(proc.readAllStandardOutput());
    if (!out.trimmed().isEmpty()) log(out.trimmed());
    if (proc.exitCode() != 0)
        throw QString(lstr("انتهى بكود خطأ: %1", "Exited with error code: %1")).arg(proc.exitCode());
}

// ====== Tools ======

QStringList Builder::checkTools() {
    QStringList tools = {"appimagetool", "linuxdeploy"};
    QStringList missing;
    for (const auto &t : tools)
        if (findTool(t).isEmpty()) missing.append(t);
    return missing;
}

void Builder::downloadTools() {
    try {
        log(lstr("جاري تنزيل الأدوات...", "Downloading tools..."));
        QString binDir = QDir::homePath() + "/.local/bin";
        QDir().mkpath(binDir);
        QList<QPair<QString,QString>> tools = {
            {"appimagetool", "https://github.com/AppImage/AppImageKit/releases/download/continuous/appimagetool-x86_64.AppImage"},
            {"linuxdeploy",  "https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage"}
        };
        for (const auto &tool : tools) {
            QString outPath = binDir + "/" + tool.first;
            log(QString(lstr("تنزيل %1...", "Downloading %1...")).arg(tool.first));
            if (QFile::exists(outPath)) { log(QString(lstr("موجود مسبقاً", "Already exists"))); continue; }
            QString dl = QStandardPaths::findExecutable("wget");
            QStringList args;
            if (!dl.isEmpty()) args << "-O" << outPath << tool.second;
            else {
                dl = QStandardPaths::findExecutable("curl");
                if (!dl.isEmpty()) args << "-L" << "-o" << outPath << tool.second;
                else throw QString("wget/curl غير موجود");
            }
            runCommand(QStringList{dl} + args, binDir);
            QFile f(outPath);
            if (f.exists()) {
                f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                 QFileDevice::ExeOwner | QFileDevice::ReadGroup |
                                 QFileDevice::ExeGroup | QFileDevice::ReadOther |
                                 QFileDevice::ExeOther);
                log(QString(lstr("تم تنزيل %1", "Downloaded %1")).arg(tool.first));
            }
        }
        setProgress(100);
        emit finished(true, lstr("✅ تم تنزيل الأدوات بنجاح", "✅ Tools downloaded successfully"));
    } catch (const QString &e) {
        setProgress(0);
        log(lstr("خطأ في تنزيل الأدوات: ", "Error downloading tools: ") + e);
        emit finished(false, lstr("❌ فشل تنزيل الأدوات", "❌ Failed to download tools"));
    }
}

// ====== Python ======

QStringList Builder::detectImports(const QString &filePath) {
    QStringList imports;
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) return imports;
    static const QStringList stdlib = {
        "os","sys","re","json","math","random","datetime","time","collections",
        "functools","itertools","pathlib","shutil","subprocess","threading",
        "multiprocessing","logging","argparse","configparser","hashlib","base64",
        "io","csv","pickle","sqlite3","xml","html","urllib","http","socket","ssl",
        "email","struct","array","statistics","decimal","fractions","enum","typing"
    };
    QString content = QString::fromUtf8(f.readAll());
    f.close();
    QRegularExpression re("^(?:from|import)\\s+([a-zA-Z_][a-zA-Z0-9_.]*)",
                          QRegularExpression::MultilineOption);
    auto it = re.globalMatch(content);
    while (it.hasNext()) {
        auto m = it.next();
        QString mod = m.captured(1).split('.').first();
        if (!stdlib.contains(mod) && !imports.contains(mod))
            imports.append(mod);
    }
    return imports;
}

QString Builder::getSystemPython() {
    QString py = QStandardPaths::findExecutable("python3");
    if (py.isEmpty()) py = QStandardPaths::findExecutable("python");
    if (py.isEmpty()) throw QString("Python غير موجود");
    return py;
}

void Builder::buildPython(const QString &projectDir, const QString &mainFile,
                          const QString &requirementsFile) {
    setProgress(10);
    log(lstr("=== بدء تغليف Python ===", "=== Starting Python packaging ==="));
    QFileInfo fi(mainFile);
    QString pythonFile = fi.isAbsolute() ? fi.absoluteFilePath()
                                         : projectDir + "/" + mainFile;
    if (!QFile::exists(pythonFile))
        throw QString(lstr("الملف غير موجود: %1", "File not found: %1")).arg(pythonFile);

    QString venvDir = m_appRoot + "/venv";
    QString pyinstallerDir = m_appRoot + "/pyinstaller";
    QDir().mkpath(venvDir); QDir().mkpath(pyinstallerDir);

    log(lstr("إنشاء بيئة افتراضية...", "Creating virtual environment..."));
    runCommand({getSystemPython(), "-m", "venv", venvDir});

    QString pip = venvDir + "/bin/pip";
    QString pyth = venvDir + "/bin/python";
    setProgress(30);
    log(lstr("تثبيت PyInstaller...", "Installing PyInstaller..."));
    runCommand({pip, "install", "pyinstaller"});

    if (QFile::exists(requirementsFile)) {
        log(lstr("تثبيت المتطلبات من requirements.txt...", "Installing dependencies from requirements.txt..."));
        try { runCommand({pip, "install", "-r", requirementsFile}); }
        catch (const QString &e) { log(lstr("تحذير: ", "Warning: ") + e); }
    } else if (!m_preApprovedImports.isEmpty()) {
        log(lstr("تثبيت المكتبات المعتمدة مسبقاً...", "Installing pre-approved libraries..."));
        for (const auto &lib : m_preApprovedImports) {
            try { runCommand({pip, "install", lib}); }
            catch (...) { log(lstr("فشل تثبيت ", "Failed to install ") + lib); }
        }
        m_preApprovedImports.clear();
    } else {
        log(lstr("requirements.txt غير موجود - اكتشاف تلقائي...", "requirements.txt not found - auto-detecting..."));
        QStringList detected = detectImports(pythonFile);
        if (!detected.isEmpty()) {
            log(lstr("المكتبات المكتشفة: ", "Detected libraries: ") + detected.join(", "));
            for (const auto &lib : detected) {
                try { runCommand({pip, "install", lib}); }
                catch (...) { log(lstr("فشل تثبيت ", "Failed to install ") + lib); }
            }
        }
    }

    QStringList allImports = detectImports(pythonFile);
    QStringList hiddenArgs;
    for (const auto &lib : allImports)
        hiddenArgs << "--hidden-import=" + lib;

    setProgress(60);
    QStringList addDataArgs;
    for (const auto &asset : {"assets", "images", "data", "static", "templates", "resources"}) {
        QString ap = projectDir + "/" + asset;
        if (QDir(ap).exists()) addDataArgs << "--add-data" << (ap + ":" + asset);
    }

    log(lstr("بناء الملف التنفيذي...", "Building executable..."));
    QStringList cmd;
    cmd << pyth << "-m" << "PyInstaller" << "--onefile" << "--distpath" << pyinstallerDir
        << addDataArgs << hiddenArgs << pythonFile;
    runCommand(cmd, projectDir);
    setProgress(100);
    log(lstr("=== تغليف Python اكتمل ===", "=== Python packaging complete ==="));
}

// ====== C++ / Go ======

void Builder::buildCpp(const QString &projectDir, const QString &outputBinary) {
    log(lstr("بناء C++...", "Building C++..."));
    if (QFile::exists(projectDir + "/CMakeLists.txt")) {
        QString bd = projectDir + "/build"; QDir().mkpath(bd);
        runCommand({"cmake", ".."}, bd);
        runCommand({"make"}, bd);
    } else if (QFile::exists(projectDir + "/Makefile")) {
        runCommand({"make"}, projectDir);
    } else if (QFile::exists(projectDir + "/main.cpp")) {
        runCommand({"g++", projectDir + "/main.cpp", "-o", outputBinary});
    } else {
        throw QString(lstr("لا يوجد CMakeLists.txt, Makefile, أو main.cpp", "No CMakeLists.txt, Makefile, or main.cpp found"));
    }
}

void Builder::buildGo(const QString &projectDir, const QString &outputBinary) {
    log(lstr("بناء Go...", "Building Go..."));
    runCommand({"go", "build", "-o", outputBinary}, projectDir);
}

// ====== Docker ======

void Builder::generateDockerfile(const QString &projectDir, const QString &appName,
                                  const QString &projectType, const QString &mainFile) {
    QString path = projectDir + "/Dockerfile.build";
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        throw QString(lstr("فشل إنشاء Dockerfile.build", "Failed to create Dockerfile.build"));
    }
    QTextStream out(&f);

    if (projectType == "python") {
        out << "FROM python:3-slim\n"
            << "WORKDIR /app\n"
            << "COPY . /app\n"
            << "RUN pip install pyinstaller\n"
            << "RUN pip install -r requirements.txt 2>/dev/null || true\n"
            << "RUN pyinstaller --onefile --distpath /output " << mainFile << "\n";
    } else if (projectType == "cpp") {
        out << "FROM gcc:latest\n"
            << "WORKDIR /app\n"
            << "COPY . /app\n"
            << "RUN if [ -f CMakeLists.txt ]; then \\\n"
            << "      cmake -B build && make -C build; \\\n"
            << "    elif [ -f Makefile ]; then \\\n"
            << "      make; \\\n"
            << "    else \\\n"
            << "      g++ -o " << appName << " main.cpp; \\\n"
            << "    fi\n";
    } else if (projectType == "go") {
        out << "FROM golang:latest\n"
            << "WORKDIR /app\n"
            << "COPY . /app\n"
            << "RUN go build -o " << appName << "\n";
    } else if (projectType == "qt") {
        out << "FROM ubuntu:latest\n"
            << "RUN apt-get update && apt-get install -y qt6-base-dev cmake g++ make\n"
            << "WORKDIR /app\n"
            << "COPY . /app\n"
            << "RUN cmake -B build && make -C build\n";
    }
    f.close();
    log(lstr("تم إنشاء Dockerfile.build", "Dockerfile.build created"));
}

bool Builder::buildWithDocker(const QString &projectDir, const QString &appName,
                               const QString &projectType, const QString &mainFile) {
    try {
        log(lstr("=== بناء باستخدام Docker ===", "=== Building with Docker ==="));
        QString docker = findTool("docker");
        if (docker.isEmpty()) {
            docker = QStandardPaths::findExecutable("docker");
            if (docker.isEmpty()) {
                log("❌ Docker غير مثبت");
                return false;
            }
        }

        setProgress(10);
        log(lstr("توليد Dockerfile...", "Generating Dockerfile..."));
        generateDockerfile(projectDir, appName, projectType, mainFile);

        setProgress(30);
        QString imageName = "snapwrapdz-" + appName.toLower().replace(QRegularExpression("[^a-z0-9-]"), "");
        log(lstr("بناء صورة Docker: ", "Building Docker image: ") + imageName);
        runCommand({docker, "build", "-t", imageName,
                    "-f", projectDir + "/Dockerfile.build", projectDir});
        setProgress(70);

        log(lstr("استخراج الملف التنفيذي...", "Extracting executable..."));
        QString outputPath = projectDir + "/" + appName;
        if (projectType == "python") {
            QDir().mkpath(projectDir + "/pyinstaller_dist");
            runCommand({docker, "cp", imageName + ":/output/.", projectDir + "/pyinstaller_dist"});
            QDirIterator it(projectDir + "/pyinstaller_dist", QDir::Files);
            if (it.hasNext()) {
                it.next();
                if (QFile::exists(outputPath)) QFile::remove(outputPath);
                QFile::copy(it.filePath(), outputPath);
                QFile(outputPath).setPermissions(
                    QFileDevice::ExeOwner|QFileDevice::ExeGroup|QFileDevice::ExeOther|
                    QFileDevice::ReadOwner|QFileDevice::ReadGroup|QFileDevice::ReadOther|
                    QFileDevice::WriteOwner);
            }
        } else {
            runCommand({docker, "cp", imageName + ":/app/" + appName, outputPath});
        }

        setProgress(90);
        log(lstr("تنظيف صورة Docker...", "Cleaning Docker image..."));
        runCommand({docker, "rmi", imageName});

        setProgress(100);
        bool ok = QFile::exists(outputPath);
        if (ok) {
            log(lstr("✅ تم البناء في Docker: ", "✅ Docker build success: ") + outputPath);
            emit finished(true, lstr("✅ تم بناء Docker بنجاح", "✅ Docker build succeeded"));
        } else {
            log(lstr("❌ لم يتم العثور على الملف التنفيذي", "❌ Executable not found"));
            emit finished(false, lstr("❌ لم يتم العثور على الملف التنفيذي", "❌ Executable not found"));
        }
        return ok;
    } catch (const QString &e) {
        log(lstr("خطأ Docker: ", "Docker error: ") + e);
        emit finished(false, lstr("خطأ Docker: ", "Docker error: ") + e);
        return false;
    }
}

// ====== Icon ======

void Builder::createPlaceholderIcon(const QString &path) {
    QImage img(32, 32, QImage::Format_ARGB32);
    img.fill(qRgba(51, 153, 255, 255));
    img.save(path, "PNG");
}

void Builder::createAppImageUpdate(const QString &appPath, const QString &appName) {
    QFileInfo fi(appPath);
    QString updateFile = fi.absolutePath() + "/" + appName + ".zsync";
    QFile f(updateFile);
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(QString("version: 1.0\nfilename: %1\n").arg(fi.fileName()).toUtf8());
    f.close();
    log(lstr("تم إنشاء ملف التحديث: ", "Update file created: ") + updateFile);
}

void Builder::signWithGpg(const QString &filePath) {
    if (m_gpgKey.isEmpty()) return;
    log(lstr("توقيع الملف بـ GPG...", "Signing file with GPG..."));
    QString gpg = findTool("gpg");
    if (gpg.isEmpty()) { log("gpg غير موجود"); return; }
    try {
        runCommand({gpg, "--detach-sign", "--armor", "-u", m_gpgKey, filePath});
        log("✓ تم توقيع " + QFileInfo(filePath).fileName());
    } catch (...) {
        log(lstr("فشل التوقيع بـ GPG", "Failed to sign with GPG"));
    }
}

void Builder::analyzePackageSize(const QString &filePath) {
    QFileInfo fi(filePath);
    if (!fi.exists()) return;
    qint64 size = fi.size();
    QString s;
    if (size > 1024 * 1024) s = QString::number(size / (1024.0 * 1024.0), 'f', 1) + " MB";
    else if (size > 1024) s = QString::number(size / 1024.0, 'f', 1) + " KB";
    else s = QString::number(size) + " B";
    log(QString(40, '='));
    log("📊 تحليل الحزمة:");
    log("   • الحجم: " + s);
    log("   • المسار: " + fi.absoluteFilePath());
    log("   • آخر تعديل: " + fi.lastModified().toString("yyyy-MM-dd HH:mm"));
    log(QString(40, '='));
}

// ====== AppImage ======

void Builder::createAppImage(const QString &exePath, const QString &appName,
                             const QString &iconPath, bool isPythonExe,
                             const QString &category) {
    log(QString(lstr("إنشاء AppImage لـ %1", "Creating AppImage for %1")).arg(appName));
    QString buildDir = QDir::tempPath() + "/SnapWrapDZ_build";
    QString appdir  = QDir::tempPath() + "/SnapWrapDZ_AppDir";
    QString appBin  = appdir + "/usr/bin";
    if (QDir(appdir).exists()) QDir(appdir).removeRecursively();
    QDir().mkpath(appBin); QDir().mkpath(buildDir);

    QString dest = appBin + "/" + appName;
    if (QFile::exists(dest)) QFile::remove(dest);
    QFile::copy(exePath, dest);
    QFile(dest).setPermissions(QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther |
                               QFileDevice::ReadOwner | QFileDevice::ReadGroup | QFileDevice::ReadOther |
                               QFileDevice::WriteOwner);

    QString apprun = appdir + "/AppRun";
    if (QFile::exists(apprun)) QFile::remove(apprun);
    QFile::link("usr/bin/" + appName, apprun);

    QString desktop = QString("[Desktop Entry]\nType=Application\nName=%1\nExec=%1\nIcon=%1\nCategories=%2;\n").arg(appName, category);
    QFile df(appdir + "/" + appName + ".desktop");
    if (df.open(QIODevice::WriteOnly)) { df.write(desktop.toUtf8()); df.close(); }

    QString iconPng = appdir + "/" + appName + ".png";
    if (!iconPath.isEmpty() && QFile::exists(iconPath)) {
        QFile::copy(iconPath, iconPng);
        QFile::copy(iconPath, appdir + "/.DirIcon");
    } else {
        createPlaceholderIcon(iconPng);
        QFile::copy(iconPng, appdir + "/.DirIcon");
    }
    QDir().mkpath(appdir + "/usr/share/icons/hicolor/48x48/apps");
    QFile::copy(iconPng, appdir + "/usr/share/icons/hicolor/48x48/apps/" + appName + ".png");

    if (isPythonExe) {
        log("appimagetool...");
        QString arch = QSysInfo::currentCpuArchitecture();
        QString out = buildDir + "/" + appName + "-" + arch + ".AppImage";
        QString t = findTool("appimagetool");
        if (t.isEmpty()) throw QString(
            lstr("appimagetool غير موجود. استخدم زر '⬇️ تحديث الأدوات' لتنزيله",
                 "appimagetool not found. Use the '⬇️ Update Tools' button to download it"));
        QProcess proc;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("ARCH", arch);
        proc.setProcessEnvironment(env);
        proc.start(t, {appdir, out});
        if (!proc.waitForStarted()) throw QString(lstr("فشل تشغيل appimagetool", "Failed to start appimagetool"));
        while (proc.waitForReadyRead(1000) || proc.state() == QProcess::Running) {
            QString o = QString::fromUtf8(proc.readAllStandardOutput());
            if (!o.trimmed().isEmpty()) log(o.trimmed());
        }
        proc.waitForFinished(3000);
        if (QFile::exists(out)) {
            QFile(out).setPermissions(QFileDevice::ExeOwner|QFileDevice::ExeGroup|QFileDevice::ExeOther|
                                      QFileDevice::ReadOwner|QFileDevice::ReadGroup|QFileDevice::ReadOther|
                                      QFileDevice::WriteOwner);
            log(lstr("تم إنشاء ", "Created ") + QFileInfo(out).fileName());
            m_resultFile = out;
        } else log(lstr("لم يتم إنشاء AppImage", "AppImage was not created"));
    } else {
        log("linuxdeploy...");
        QString t = findTool("linuxdeploy");
        if (t.isEmpty()) throw QString(
            lstr("linuxdeploy غير موجود. استخدم زر '⬇️ تحديث الأدوات' لتنزيله",
                 "linuxdeploy not found. Use the '⬇️ Update Tools' button to download it"));
        QStringList ldArgs = {t, "--appdir", appdir, "--desktop-file", appdir+"/"+appName+".desktop"};
        QString iconFile = appdir + "/" + appName + ".png";
        if (QFile::exists(iconFile)) ldArgs << "--icon-file" << iconFile;
        ldArgs << "--output" << "appimage";
        runCommand(ldArgs, appdir);
        QDirIterator it(appdir, {"*.AppImage"}, QDir::Files);
        while (it.hasNext()) {
            it.next();
            QString d = buildDir + "/" + it.fileName();
            if (QFile::exists(d)) QFile::remove(d);
            QFile::rename(it.filePath(), d);
            m_resultFile = d;
            log(lstr("تم إنشاء AppImage", "AppImage created"));
        }
        if (m_resultFile.isEmpty()) log(lstr("لم يتم العثور على AppImage", "AppImage not found"));
    }
}

// ====== .deb ======

void Builder::buildDeb(const QString &projectDir, const QString &appName,
                       const QString &exePath, const QString &iconPath,
                       const QString &appRoot, const QString &version,
                       const QString &description, const QString &devName,
                       const QString &devEmail, const QString &devWebsite,
                       const QString &category) {
    setProgress(10);
    log(QString(lstr("إنشاء حزمة .deb لـ %1", "Creating .deb package for %1")).arg(appName));

    QString tool = QStandardPaths::findExecutable("dpkg-deb");
    if (tool.isEmpty()) throw QString(
        lstr("dpkg-deb غير مثبت. قم بتشغيل:\n  sudo apt install dpkg-dev\nأو على Fedora:\n  sudo dnf install dpkg-devel",
             "dpkg-deb not installed. Run:\n  sudo apt install dpkg-dev\nOr on Fedora:\n  sudo dnf install dpkg-devel"));
    if (!QFile::exists(exePath)) throw QString(lstr("الملف التنفيذي غير موجود: %1", "Executable not found: %1")).arg(exePath);

    setProgress(20);
    QString debDir = QDir::tempPath() + "/SnapWrapDZ_deb";
    if (QDir(debDir).exists()) QDir(debDir).removeRecursively();
    QDir().mkpath(debDir + "/DEBIAN");
    QDir().mkpath(debDir + "/usr/bin");
    QDir().mkpath(debDir + "/usr/share/applications");
    QDir().mkpath(debDir + "/usr/share/icons/hicolor/48x48/apps");
    QDir().mkpath(debDir + "/usr/share/doc/" + appName);
    log(lstr("هيكل الحزمة جاهز", "Package structure ready"));

    setProgress(40);
    QString arch = QSysInfo::currentCpuArchitecture();
    if (arch == "x86_64") arch = "amd64";
    else if (arch.contains("86")) arch = "i386";
    else if (arch.contains("aarch64")) arch = "arm64";

    QString ver = version.isEmpty() ? "1.0.0" : version;
    QString desc = description.isEmpty() ? appName + " package" : description;
    QString maint = devName.isEmpty() ? appName : devName;
    if (!devEmail.isEmpty()) maint += " <" + devEmail + ">";

    QString homepage;
    if (!devWebsite.isEmpty()) homepage = QString("Homepage: %1\n").arg(devWebsite);
    QString control = QString("Package: %1\nVersion: %2\nSection: utils\nPriority: optional\nArchitecture: %3\nMaintainer: %4\n%6Description: %5\n")
        .arg(appName, ver, arch, maint, desc, homepage);
    QFile cf(debDir + "/DEBIAN/control");
    if (cf.open(QIODevice::WriteOnly)) { cf.write(control.toUtf8()); cf.close(); }

    setProgress(60);
    QFile::copy(exePath, debDir + "/usr/bin/" + appName);
    QFile(debDir + "/usr/bin/" + appName).setPermissions(
        QFileDevice::ExeOwner|QFileDevice::ExeGroup|QFileDevice::ExeOther|
        QFileDevice::ReadOwner|QFileDevice::ReadGroup|QFileDevice::ReadOther|
        QFileDevice::WriteOwner);

    QString desktop = QString("[Desktop Entry]\nType=Application\nName=%1\nExec=%1\nIcon=%1\nCategories=%2;\n").arg(appName, category);
    QFile df(debDir + "/usr/share/applications/" + appName + ".desktop");
    if (df.open(QIODevice::WriteOnly)) { df.write(desktop.toUtf8()); df.close(); }

    QFile docf(debDir + "/usr/share/doc/" + appName + "/copyright");
    if (docf.open(QIODevice::WriteOnly)) { docf.write(("Copyright " + ver + " " + maint + "\n").toUtf8()); docf.close(); }

    if (!iconPath.isEmpty() && QFile::exists(iconPath))
        QFile::copy(iconPath, debDir + "/usr/share/icons/hicolor/48x48/apps/" + appName + ".png");

    setProgress(80);
    log(lstr("بناء .deb باستخدام dpkg-deb...", "Building .deb using dpkg-deb..."));
    QString out = QDir::tempPath() + "/SnapWrapDZ_deb/" + appName + "_" + ver + "_" + arch + ".deb";
    QDir().mkpath(QDir::tempPath() + "/SnapWrapDZ_deb");
    if (QFile::exists(out)) QFile::remove(out);
    runCommand({tool, "--build", debDir, out});

    setProgress(100);
    if (QFile::exists(out)) {
        log(lstr("تم إنشاء ", "Created ") + QFileInfo(out).fileName());
        log(QString(lstr("الحجم: %1 كيلوبايت", "Size: %1 KB")).arg(QFileInfo(out).size() / 1024));
        m_resultFile = out;
    } else throw QString(lstr("فشل إنشاء .deb", "Failed to create .deb"));
}

// ====== .rpm ======

void Builder::buildRpm(const QString &projectDir, const QString &appName,
                       const QString &exePath, const QString &iconPath,
                       const QString &appRoot, const QString &version,
                       const QString &description, const QString &devName,
                       const QString &devEmail, const QString &devWebsite,
                       const QString &category) {
    setProgress(10);
    log(QString(lstr("إنشاء حزمة .rpm لـ %1", "Creating .rpm package for %1")).arg(appName));

    QString tool = QStandardPaths::findExecutable("rpmbuild");
    if (tool.isEmpty()) throw QString(
        lstr("rpmbuild غير مثبت. قم بتشغيل:\n  sudo apt install rpm\nأو على Fedora:\n  sudo dnf install rpm-build",
             "rpmbuild not installed. Run:\n  sudo apt install rpm\nOr on Fedora:\n  sudo dnf install rpm-build"));
    if (!QFile::exists(exePath)) throw QString(lstr("الملف التنفيذي غير موجود: %1", "Executable not found: %1")).arg(exePath);

    setProgress(20);
    QString rpmDir = QDir::tempPath() + "/SnapWrapDZ_rpm";
    if (QDir(rpmDir).exists()) QDir(rpmDir).removeRecursively();
    QDir().mkpath(rpmDir + "/BUILD");
    QDir().mkpath(rpmDir + "/RPMS");
    QDir().mkpath(rpmDir + "/SOURCES");
    QDir().mkpath(rpmDir + "/SPECS");
    QDir().mkpath(rpmDir + "/SRPMS");
    log(lstr("هيكل RPM جاهز", "RPM structure ready"));

    setProgress(40);
    QString arch = QSysInfo::currentCpuArchitecture();
    if (arch == "x86_64") arch = "x86_64";
    else if (arch.contains("86")) arch = "i386";
    else if (arch.contains("aarch64")) arch = "aarch64";
    else arch = "noarch";

    QString ver = version.isEmpty() ? "1.0.0" : version;
    QString desc = description.isEmpty() ? appName + " package" : description;
    QString maint = devName.isEmpty() ? appName : devName;
    if (!devEmail.isEmpty()) maint += " <" + devEmail + ">";
    QString url;
    if (!devWebsite.isEmpty()) url = QString("Url: %1\n").arg(devWebsite);

    // Create staging directory with installable files
    QString stagingDir = rpmDir + "/staging";
    QDir().mkpath(stagingDir + "/usr/bin");
    QDir().mkpath(stagingDir + "/usr/share/applications");
    QDir().mkpath(stagingDir + "/usr/share/icons/hicolor/48x48/apps");
    QDir().mkpath(stagingDir + "/usr/share/doc/" + appName);

    QFile::copy(exePath, stagingDir + "/usr/bin/" + appName);
    QFile(stagingDir + "/usr/bin/" + appName).setPermissions(
        QFileDevice::ExeOwner|QFileDevice::ExeGroup|QFileDevice::ExeOther|
        QFileDevice::ReadOwner|QFileDevice::ReadGroup|QFileDevice::ReadOther|
        QFileDevice::WriteOwner);

    QString desktop = QString("[Desktop Entry]\nType=Application\nName=%1\nExec=%1\nIcon=%1\nCategories=%2;\n").arg(appName, category);
    QFile df(stagingDir + "/usr/share/applications/" + appName + ".desktop");
    if (df.open(QIODevice::WriteOnly)) { df.write(desktop.toUtf8()); df.close(); }

    if (!iconPath.isEmpty() && QFile::exists(iconPath))
        QFile::copy(iconPath, stagingDir + "/usr/share/icons/hicolor/48x48/apps/" + appName + ".png");
    else
        createPlaceholderIcon(stagingDir + "/usr/share/icons/hicolor/48x48/apps/" + appName + ".png");

    // Write SPEC file with %install section
    QString spec = QString(
        "Name: %1\n"
        "Version: %2\n"
        "Release: 1\n"
        "Summary: %3\n"
        "License: Proprietary\n"
        "%4"
        "Group: Applications/Utilities\n"
        "%5"
        "BuildArch: %6\n"
        "\n"
        "%description\n"
        "%3\n"
        "\n"
        "%install\n"
        "cp -r %7/* %{buildroot}/\n"
        "\n"
        "%files\n"
        "/usr/bin/%1\n"
        "/usr/share/applications/%1.desktop\n"
        "/usr/share/icons/hicolor/48x48/apps/%1.png\n"
        "/usr/share/doc/%1\n"
        "\n"
        "%doc\n"
        "/usr/share/doc/%1\n"
    ).arg(appName, ver, desc, url, maint.isEmpty() ? "" : QString("Packager: %1\n").arg(maint), arch, stagingDir);

    QFile sf(rpmDir + "/SPECS/" + appName + ".spec");
    if (sf.open(QIODevice::WriteOnly)) { sf.write(spec.toUtf8()); sf.close(); }

    setProgress(70);
    log(lstr("بناء .rpm باستخدام rpmbuild...", "Building .rpm using rpmbuild..."));
    QString outDir = rpmDir + "/RPMS/" + arch;
    QDir().mkpath(outDir);
    QString dbPath = "/tmp/rpmdb_" + appName;
    QDir().mkpath(dbPath);
    runCommand({tool, "-bb",
                "--define", "_topdir " + rpmDir,
                "--define", "_dbpath " + dbPath,
                rpmDir + "/SPECS/" + appName + ".spec"});

    setProgress(90);
    // Find the built RPM
    QDirIterator it(outDir, {"*.rpm"}, QDir::Files);
    QString out;
    while (it.hasNext()) {
        it.next();
        out = it.filePath();
    }

    if (!out.isEmpty() && QFile::exists(out)) {
        log(lstr("تم إنشاء ", "Created ") + QFileInfo(out).fileName());
        log(QString(lstr("الحجم: %1 كيلوبايت", "Size: %1 KB")).arg(QFileInfo(out).size() / 1024));
        m_resultFile = out;
    } else throw QString(lstr("فشل إنشاء .rpm", "Failed to create .rpm"));

    setProgress(100);
}

// ====== Arch Linux (.pkg.tar.zst) ======

void Builder::buildArchPkg(const QString &projectDir, const QString &appName,
                           const QString &exePath, const QString &iconPath,
                           const QString &appRoot, const QString &version,
                           const QString &description, const QString &devName,
                           const QString &devEmail, const QString &devWebsite,
                           const QString &category) {
    setProgress(10);
    log(QString(lstr("إنشاء حزمة Arch لـ %1", "Creating Arch package for %1")).arg(appName));
    if (!QFile::exists(exePath)) throw QString(lstr("الملف التنفيذي غير موجود: %1", "Executable not found: %1")).arg(exePath);

    QString arch = QSysInfo::currentCpuArchitecture();
    if (arch == "x86_64") arch = "x86_64";
    else if (arch.contains("86")) arch = "i686";
    else if (arch.contains("aarch64")) arch = "aarch64";

    QString ver = version.isEmpty() ? "1.0.0" : version;
    QString desc = description.isEmpty() ? appName + " package" : description;
    QString maint = devName.isEmpty() ? appName : devName;
    if (!devEmail.isEmpty()) maint += " <" + devEmail + ">";

    setProgress(20);
    QString pkgDir = QDir::tempPath() + "/SnapWrapDZ_arch";
    if (QDir(pkgDir).exists()) QDir(pkgDir).removeRecursively();
    QDir().mkpath(pkgDir);

    // Create package root with files
    QDir().mkpath(pkgDir + "/usr/bin");
    QDir().mkpath(pkgDir + "/usr/share/applications");
    QDir().mkpath(pkgDir + "/usr/share/icons/hicolor/48x48/apps");
    QDir().mkpath(pkgDir + "/usr/share/doc/" + appName);

    QFile::copy(exePath, pkgDir + "/usr/bin/" + appName);
    QFile(pkgDir + "/usr/bin/" + appName).setPermissions(
        QFileDevice::ExeOwner|QFileDevice::ExeGroup|QFileDevice::ExeOther|
        QFileDevice::ReadOwner|QFileDevice::ReadGroup|QFileDevice::ReadOther|
        QFileDevice::WriteOwner);

    QString desktop = QString("[Desktop Entry]\nType=Application\nName=%1\nExec=%1\nIcon=%1\nCategories=%2;\n").arg(appName, category);
    QFile df(pkgDir + "/usr/share/applications/" + appName + ".desktop");
    if (df.open(QIODevice::WriteOnly)) { df.write(desktop.toUtf8()); df.close(); }

    if (!iconPath.isEmpty() && QFile::exists(iconPath))
        QFile::copy(iconPath, pkgDir + "/usr/share/icons/hicolor/48x48/apps/" + appName + ".png");

    setProgress(40);

    // Calculate installed size
    qint64 totalSize = 0;
    QDirIterator szIt(pkgDir, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (szIt.hasNext()) { szIt.next(); totalSize += szIt.fileInfo().size(); }

    // Generate .PKGINFO metadata
    QString pkgInfo = QString(
        "pkgname = %1\n"
        "pkgver = %2-1\n"
        "pkgdesc = %3\n"
        "url = %4\n"
        "builddate = %5\n"
        "packager = %6\n"
        "size = %7\n"
        "arch = %8\n"
        "license = Proprietary\n"
    ).arg(appName, ver, desc,
          devWebsite.isEmpty() ? "" : devWebsite,
          QString::number(QDateTime::currentSecsSinceEpoch()),
          maint,
          QString::number(totalSize), arch);

    QFile pf(pkgDir + "/.PKGINFO");
    if (pf.open(QIODevice::WriteOnly)) { pf.write(pkgInfo.toUtf8()); pf.close(); }

    setProgress(60);
    log(lstr("إنشاء الحزمة...", "Creating package..."));

    QString out = QDir::tempPath() + "/SnapWrapDZ_arch/" + appName + "-" + ver + "-1-" + arch + ".pkg.tar.zst";
    QDir().mkpath(QDir::tempPath() + "/SnapWrapDZ_arch");
    if (QFile::exists(out)) QFile::remove(out);

    // Build package using fakeroot + tar + zstd
    QString fakeroot = QStandardPaths::findExecutable("fakeroot");
    QString tar = QStandardPaths::findExecutable("tar");
    if (tar.isEmpty()) throw QString(
        lstr("tar غير موجود. قم بتشغيل:\n  sudo apt install tar",
             "tar not installed. Run:\n  sudo apt install tar"));

    if (!fakeroot.isEmpty()) {
        runCommand({fakeroot, tar, "-c", "--zst",
                    "-f", out,
                    "-C", pkgDir,
                    ".PKGINFO", "usr"});
    } else {
        log(lstr("fakeroot غير موجود، سيتم إنشاء الحزمة بدونه", "fakeroot not found, creating package without it"));
        runCommand({tar, "-c", "--zst",
                    "-f", out,
                    "-C", pkgDir,
                    ".PKGINFO", "usr"});
    }

    setProgress(100);
    if (QFile::exists(out)) {
        log(lstr("تم إنشاء ", "Created ") + QFileInfo(out).fileName());
        log(QString(lstr("الحجم: %1 كيلوبايت", "Size: %1 KB")).arg(QFileInfo(out).size() / 1024));
        m_resultFile = out;
    } else throw QString(lstr("فشل إنشاء حزمة Arch", "Failed to create Arch package"));
}

// ====== Build Executable Only ======

void Builder::buildExecutableOnly(const QString &projectType, const QString &projectDir,
                                  const QString &appName, const QString &mainFile) {
    try {
        log(QString(lstr("بناء التنفيذي: %1", "Building executable: %1")).arg(projectType));
        if (projectType == "python")
            buildPython(projectDir, mainFile, projectDir + "/requirements.txt");
        else if (projectType == "cpp" || projectType == "qt") {
            QString out = projectDir + "/" + appName;
            buildCpp(projectDir, out);
        } else if (projectType == "go") {
            QString out = projectDir + "/" + appName;
            buildGo(projectDir, out);
        }
        setProgress(100);
        emit finished(true, lstr("تم البناء بنجاح", "Build succeeded"));
    } catch (const QString &e) {
        setProgress(0);
        log(lstr("خطأ: ", "Error: ") + e);
        emit finished(false, e);
    }
}

// ====== Package Only ======

void Builder::packageAppOnly(const QString &outputFormat, const QString &projectType,
                             const QString &projectDir, const QString &appName,
                             const QString &exePath, const QString &iconPath,
                             const QString &appRoot, const QString &mainFile,
                             const QString &version, const QString &description,
                             const QString &devName, const QString &devEmail,
                             const QString &devWebsite,
                             const QString &outputPath,
                             const QString &category) {
    try {
        m_outputPath = outputPath;
        m_resultFile.clear();
        log(QString(lstr("التغليف: %1", "Packaging: %1")).arg(outputFormat));

        QString exe;
        if (!exePath.isEmpty() && QFile::exists(exePath)) {
            exe = exePath;
        } else if (projectType == "python") {
            QString fn = QFileInfo(mainFile).completeBaseName();
            exe = appRoot + "/pyinstaller/" + fn;
            if (!QFile::exists(exe)) exe = appRoot + "/pyinstaller/dist/" + fn;
        } else if (projectType == "cpp" || projectType == "go" || projectType == "qt") {
            exe = projectDir + "/" + appName;
        }

        if (exe.isEmpty() || !QFile::exists(exe)) {
            log(QString(60, '='));
            log(lstr("خطأ: لم يتم العثور على الملف التنفيذي", "Error: Executable not found"));
            log(QString(60, '='));
            log(lstr("الخطوات:", "Steps:"));
            log(lstr("  1. اضغط 'بناء ملف تنفيذي' أولاً", "  1. Click 'Build Executable' first"));
            log(lstr("  2. ثم اضغط زر التغليف", "  2. Then click the Package button"));
            log(lstr("المسار المتوقع: ", "Expected path: ") + exe);
            setProgress(0);
            emit finished(false, lstr("الملف التنفيذي غير موجود", "Executable not found"));
            return;
        }

        setProgress(10);
        if (outputFormat == "AppImage") {
            bool isPy = (projectType == "python");
            createAppImage(exe, appName, iconPath, isPy, category);
        } else if (outputFormat == ".deb") {
            buildDeb(projectDir, appName, exe, iconPath, appRoot,
                     version, description, devName, devEmail, devWebsite, category);
        } else if (outputFormat == ".rpm") {
            buildRpm(projectDir, appName, exe, iconPath, appRoot,
                     version, description, devName, devEmail, devWebsite, category);
        } else if (outputFormat == ".pkg.tar.zst") {
            buildArchPkg(projectDir, appName, exe, iconPath, appRoot,
                         version, description, devName, devEmail, devWebsite, category);
        } else if (outputFormat == "Windows (.exe)") {
            log("Windows (.exe) " + lstr("غير مدعوم بعد", "not yet supported"));
            emit finished(false, lstr("تنسيق غير مدعوم", "Unsupported format"));
            return;
        } else {
            log(lstr("تنسيق غير مدعوم", "Unsupported format"));
            emit finished(false, lstr("تنسيق غير مدعوم", "Unsupported format"));
            return;
        }

        // Handle output path if specified
        QString finalPath;
        if (!m_outputPath.isEmpty() && !m_resultFile.isEmpty()) {
            if (QFile::exists(m_outputPath)) QFile::remove(m_outputPath);
            if (QFile::copy(m_resultFile, m_outputPath))
                finalPath = m_outputPath;
            else
                finalPath = m_resultFile;
        } else if (!m_resultFile.isEmpty()) {
            finalPath = m_resultFile;
        }

        setProgress(100);
        if (!finalPath.isEmpty()) {
            log(lstr("تم الحفظ: ", "Saved: ") + finalPath);
            analyzePackageSize(finalPath);
            signWithGpg(finalPath);
            createAppImageUpdate(finalPath, appName);
            emit finished(true, lstr("✅ تم التغليف بنجاح!\nالملف: ", "✅ Packaging succeeded!\nFile: ") + finalPath);
        } else {
            emit finished(false, lstr("فشل التغليف - لم يتم إنشاء الملف", "Packaging failed - file was not created"));
        }
    } catch (const QString &e) {
        setProgress(0);
        log(lstr("خطأ: ", "Error: ") + e);
        emit finished(false, e);
    }
}

// ====== Build & Package ======

void Builder::buildAndPackage(const QString &projectType, const QString &projectDir,
                              const QString &appName, const QString &mainFile,
                              const QString &iconPath, const QString &appRoot,
                              const QString &outputFormat,
                              const QString &version, const QString &description,
                              const QString &devName, const QString &devEmail,
                              const QString &devWebsite) {
    try {
        log(""); log(QString(60, '='));
        log(lstr("المرحلة 1/2: بناء الملف التنفيذي", "Phase 1/2: Building executable"));
        log(QString(60, '='));

        if (projectType == "python")
            buildPython(projectDir, mainFile, projectDir + "/requirements.txt");
        else if (projectType == "cpp" || projectType == "qt") {
            QString out = projectDir + "/" + appName;
            buildCpp(projectDir, out);
        } else if (projectType == "go") {
            QString out = projectDir + "/" + appName;
            buildGo(projectDir, out);
        }

        log(""); log(QString(60, '='));
        log(lstr("المرحلة 2/2: تغليف التطبيق", "Phase 2/2: Packaging application"));
        log(QString(60, '='));
        QThread::msleep(500);

        packageAppOnly(outputFormat, projectType, projectDir, appName,
                       "", iconPath, appRoot, mainFile,
                       version, description, devName, devEmail, devWebsite);
    } catch (const QString &e) {
        setProgress(0);
        log(lstr("خطأ: ", "Error: ") + e);
        emit finished(false, e);
    }
}

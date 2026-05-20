#include "translations.h"

Translations &Translations::instance() {
    static Translations inst;
    return inst;
}

Translations::Translations() {
    m_data = {
        {"title", {"باكدز - منشئ الحزم", "SnapWrapDZ - Package Builder"}},
        {"app_name", {"اسم التطبيق:", "App Name:"}},
        {"project_type", {"نوع المشروع:", "Project Type:"}},
        {"select_project", {"مسار المشروع:", "Project Path:"}},
        {"browse_project", {"تصفح...", "Browse..."}},
        {"select_icon", {"أيقونة التطبيق:", "App Icon:"}},
        {"browse_icon", {"تصفح...", "Browse..."}},
        {"clear_icon", {"إزالة", "Clear"}},
        {"no_icon", {"لم يتم تحديد أيقونة", "No Icon Selected"}},
        {"build_executable", {"🛠️ بناء ملف تنفيذي", "🛠️ Build Executable"}},
        {"build_and_package", {"بناء وتغليف", "Build & Package"}},
        {"copy_logs", {"📋 نسخ السجل", "📋 Copy Logs"}},
        {"download_tools", {"⬇️ تحديث الأدوات", "⬇️ Update Tools"}},
        {"status_ready", {"✅ جاهز للعمل", "✅ Ready"}},
        {"status_tools_missing", {"❌ أدوات ناقصة", "❌ Tools Missing"}},
        {"select_python_file", {"اختر ملف Python الرئيسي:", "Select Main Python File:"}},
        {"select_executable", {"اختر الملف التنفيذي:", "Select Executable:"}},
        {"switch_language", {"🌐 English", "🌐 العربية"}},
        {"success", {"✅ نجاح", "✅ Success"}},
        {"error", {"❌ خطأ", "❌ Error"}},
        {"info", {"معلومات", "Information"}},
        {"warning", {"تنبيه", "Warning"}},
        {"tools_already_exist", {"الأدوات موجودة بالفعل", "Tools already exist"}},
        {"project_folder", {"مجلد المشروع", "Project Folder"}},
        {"python_file", {"ملف Python", "Python File"}},
        {"executable_file", {"ملف تنفيذي", "Executable File"}},
        {"control_panel", {"العمليات", "Operations"}},
        {"build_logs", {"سجل العمليات", "Build Logs"}},
        {"system_status", {"حالة النظام", "System Status"}},
        {"clean_project", {"🧹 تنظيف المخلفات", "🧹 Clean Junk"}},
        {"open_output", {"📂 فتح المجلد", "📂 Open Folder"}},
        {"advanced_settings", {"⚙️ خيارات إضافية", "⚙️ Advanced Options"}},
        {"version_info", {"رقم الإصدار:", "Version:"}},
        {"description", {"الوصف", "Description"}},
        {"release_date", {"تاريخ الإصدار:", "Release Date:"}},
        {"project_settings", {"إعدادات المشروع", "Project Settings"}},
        {"dev_info", {"معلومات المطور", "Developer Info"}},
        {"dev_name", {"اسم المطور:", "Developer Name:"}},
        {"dev_email", {"البريد الإلكتروني:", "Email:"}},
        {"dev_website", {"الموقع الإلكتروني:", "Website:"}},
        {"app_id", {"معرف التطبيق (App ID):", "App ID (Reverse DNS):"}},
        {"deb_success", {"✅ تم إنشاء حزمة .deb بنجاح", "✅ .deb package created successfully"}},
        {"deb_error", {"❌ فشل إنشاء حزمة .deb", "❌ Failed to create .deb package"}},
        {"deb_tools_missing", {"dpkg-deb غير مثبت", "dpkg-deb is not installed"}},
        {"select_exe", {"اختر الملف التنفيذي:", "Select Executable:"}},
        {"output_format", {"التنسيق:", "Format:"}},
        {"browse", {"تصفح...", "Browse..."}},
        {"exe_not_selected", {"لم يتم اختيار ملف تنفيذي", "No executable selected"}},
        {"select_format", {"اختر التنسيق:", "Select Format:"}},
        {"operation_running", {"عملية قيد التشغيل", "Operation in progress"}},
        {"cancelled", {"ألغي", "Cancelled"}},
        {"docker_build", {"🐳 بناء في Docker", "🐳 Docker Build"}},
        {"docker_not_found", {"Docker غير مثبت", "Docker not installed"}},
        {"suggest_libs_title", {"المكتبات المكتشفة", "Detected Libraries"}},
        {"suggest_libs_msg", {"المكتبات التالية غير مثبتة. اختر ما تريد تثبيته:", "The following libraries are not installed. Choose which to install:"}},
        {"install_selected", {"تثبيت المحدد", "Install Selected"}},
        {"skip_install", {"تخطي", "Skip"}},
        {"clean_success", {"تم التنظيف", "Cleaned successfully"}},
        {"already_clean", {"نظيف بالفعل", "Already clean"}},
        {"no_output_dir", {"لا يوجد مجلد مخرجات", "No output folder"}},
        {"copied", {"تم النسخ", "Copied"}},
        {"system_info", {"النظام: %1 - Qt %2", "System: %1 - Qt %2"}},
        {"menu_file", {"ملف", "File"}},
        {"menu_new_project", {"مشروع جديد", "New Project"}},
        {"menu_open_project", {"فتح مشروع", "Open Project"}},
        {"menu_save_project", {"حفظ المشروع", "Save Project"}},
        {"menu_check_versions", {"فحص الإصدارات", "Check Versions"}},
        {"menu_exit", {"خروج", "Exit"}},
        {"menu_build", {"بناء", "Build"}},
        {"menu_package", {"تغليف", "Package"}},
        {"log_level", {"مستوى السجل:", "Log Level:"}},
        {"log_all", {"الكل", "All"}},
        {"log_info", {"معلومات", "Info"}},
        {"log_warn", {"تحذيرات", "Warnings"}},
        {"log_error", {"أخطاء", "Errors"}},
        {"menu_tools", {"أدوات", "Tools"}},
        {"menu_dark_mode", {"🌙 الوضع الداكن", "🌙 Dark Mode"}},
        {"menu_help", {"مساعدة", "Help"}},
        {"menu_about", {"حول", "About"}},
        {"filter_log", {"🔍 بحث...", "🔍 Search..."}},
        {"output_path", {"مسار الإخراج:", "Output Path:"}},
        {"theme", {"السمة:", "Theme:"}},
        {"theme_dark", {"داكن", "Dark"}},
        {"theme_light", {"فاتح", "Light"}},
        {"preview_desc", {"👁️ معاينة", "👁️ Preview"}},
        {"select_output_dir", {"اختر مجلد الإخراج", "Select Output Directory"}},
        {"no_description", {"لا يوجد وصف للمعاينة", "No description to preview"}},
        {"clear_fields", {"🗑️ مسح الحقول", "🗑️ Clear Fields"}},
        {"menu_category", {"تصنيف القائمة:", "Menu Category:"}},
        {"deb_preview_note", {"هذه معاينة لكيفية ظهور الوصف في الحزمة", "This is a preview of how the description will appear in the package"}},
        {"clear_log", {"🗑️ مسح السجل", "🗑️ Clear Log"}},
        {"cancel", {"إلغاء", "Cancel"}},
        {"gpg_key", {"مفتاح GPG:", "GPG Key:"}},
        {"gpg_key_placeholder", {"اختياري...", "Optional..."}},
        {"about_text", {
            "باكدز (SnapWrapDZ) v1.0\n"
            "————————————\n"
            "المطور: linuxlaghouatalgeria\n"
            "————————————\n"
            "✨ الميزات:\n"
            "• بناء Python (PyInstaller) و C++ و Go\n"
            "• إخراج: AppImage - .deb - Windows (.exe)\n"
            "• واجهة عربية/إنجليزية مع دعم RTL\n"
            "• وضع داكن مدمج\n"
            "• كشف المكتبات تلقائيًا\n"
            "• تنظيف المشروع بنقرة واحدة\n"
            "• حفظ الإعدادات بشكل دائم",
            "SnapWrapDZ (SnapWrapDZ) v1.0\n"
            "————————————\n"
            "Developer: linuxlaghouatalgeria\n"
            "————————————\n"
            "✨ Features:\n"
            "• Build Python (PyInstaller), C++, Go\n"
            "• Output: AppImage - .deb - Windows (.exe)\n"
            "• Arabic/English UI with RTL support\n"
            "• Built-in dark mode\n"
            "• Auto-detect imports & dependencies\n"
            "• One-click project cleanup\n"
            "• Persistent settings storage"
        }},
    };
}

void Translations::setLanguage(const QString &lang) { m_lang = lang; }

QString Translations::get(const QString &key) const {
    if (!m_data.contains(key)) return key;
    const auto &e = m_data[key];

    return m_lang == "ar" ? e.ar : e.en;
}

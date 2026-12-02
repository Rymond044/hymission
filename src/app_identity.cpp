#include "app_identity.hpp"

#include <algorithm>
#include <gio/gdesktopappinfo.h>
#include <gio/gio.h>
#include <glib.h>

namespace hymission {
namespace {
std::string normalized(std::string value) {
    if (value.ends_with(".desktop"))
        value.resize(value.size() - 8);
    char *lower = g_utf8_casefold(value.c_str(), -1);
    value = lower ? lower : value;
    g_free(lower);
    return value;
}

std::string keyString(GKeyFile *file, const char *group, const char *key) {
    char *value = g_key_file_get_string(file, group, key, nullptr);
    std::string result = value ? value : "";
    g_free(value);
    return result;
}

bool isFile(const std::filesystem::path &path) {
    std::error_code error;
    return std::filesystem::is_regular_file(path, error);
}

std::string iconTheme() {
    GKeyFile *file = g_key_file_new();
    std::string theme;
    for (const char *version : {"gtk-3.0", "gtk-4.0"}) {
        const auto path = std::filesystem::path(g_get_user_config_dir()) / version / "settings.ini";
        if (g_key_file_load_from_file(file, path.c_str(), G_KEY_FILE_NONE, nullptr))
            theme = keyString(file, "Settings", "gtk-icon-theme-name");
        if (!theme.empty())
            break;
    }
    g_key_file_unref(file);
    if (!theme.empty())
        return theme;
    auto *source = g_settings_schema_source_get_default();
    auto *schema = source ? g_settings_schema_source_lookup(source, "org.gnome.desktop.interface", TRUE) : nullptr;
    if (schema) {
        GSettings *settings = g_settings_new_full(schema, nullptr, nullptr);
        char *value = g_settings_get_string(settings, "icon-theme");
        theme = value ? value : "";
        g_free(value);
        g_object_unref(settings);
        g_settings_schema_unref(schema);
    }
    return theme.empty() ? "hicolor" : theme;
}
} // namespace

void AppIdentityCache::loadTheme(const std::string &theme, std::vector<std::string> &visited) {
    // Имена тем и относительные каталоги не должны выходить за пределы темы.
    if (theme.empty() || theme.find('/') != std::string::npos || theme == ".." || std::find(visited.begin(), visited.end(), theme) != visited.end())
        return;
    visited.push_back(theme);
    std::vector<std::string> inherited;
    for (const auto &root : m_iconRoots) {
        const auto base = root / theme;
        GKeyFile *index = g_key_file_new();
        if (g_key_file_load_from_file(index, (base / "index.theme").c_str(), G_KEY_FILE_NONE, nullptr)) {
            for (const char *key : {"Directories", "ScaledDirectories"}) {
                const std::string dirs = keyString(index, "Icon Theme", key);
                gchar **values = g_strsplit(dirs.c_str(), ",", -1);
                std::vector<std::pair<int, std::filesystem::path>> ranked;
                for (auto **value = values; *value; ++value) {
                    const std::string dir = g_strstrip(*value);
                    const auto relative = std::filesystem::path(dir);
                    if (dir.empty() || relative.is_absolute() || std::find(relative.begin(), relative.end(), "..") != relative.end())
                        continue;
                    const int size = g_key_file_get_integer(index, dir.c_str(), "Size", nullptr);
                    const int scale = std::max(1, g_key_file_get_integer(index, dir.c_str(), "Scale", nullptr));
                    const bool scalable = keyString(index, dir.c_str(), "Type") == "Scalable";
                    ranked.emplace_back(scalable ? 0 : std::abs(size * scale - 64), base / relative);
                }
                std::stable_sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
                for (const auto &[rank, path] : ranked)
                    m_iconDirectories.push_back(path);
                g_strfreev(values);
            }
            const std::string parents = keyString(index, "Icon Theme", "Inherits");
            gchar **values = g_strsplit(parents.c_str(), ",", -1);
            for (auto **value = values; *value; ++value)
                if (**value)
                    inherited.emplace_back(g_strstrip(*value));
            g_strfreev(values);
        }
        g_key_file_unref(index);
        m_iconDirectories.push_back(base);
    }
    for (const auto &parent : inherited)
        loadTheme(parent, visited);
}

std::string AppIdentityCache::findIcon(const std::string &name) const {
    if (name.empty())
        return {};
    const auto path = std::filesystem::path(name);
    if (path.is_absolute())
        return isFile(path) ? name : "";
    if (name.find('/') != std::string::npos)
        return {};
    for (const auto &dir : m_iconDirectories) {
        if (path.has_extension() && isFile(dir / name))
            return (dir / name).string();
        for (const char *extension : {".svg", ".png", ".svgz"}) {
            const auto candidate = dir / (name + extension);
            if (isFile(candidate))
                return candidate.string();
        }
    }
    return {};
}

void AppIdentityCache::loadApplications() {
    m_loaded = true;
    m_iconRoots.emplace_back(std::filesystem::path(g_get_user_data_dir()) / "icons");
    m_iconRoots.emplace_back(std::filesystem::path(g_get_home_dir()) / ".icons");
    for (auto *dir = g_get_system_data_dirs(); *dir; ++dir)
        m_iconRoots.emplace_back(std::filesystem::path(*dir) / "icons");
    std::vector<std::string> visited;
    loadTheme(iconTheme(), visited);
    loadTheme("hicolor", visited);
    for (auto *dir = g_get_system_data_dirs(); *dir; ++dir)
        m_iconDirectories.emplace_back(std::filesystem::path(*dir) / "pixmaps");

    GList *apps = g_app_info_get_all();
    // Сначала desktop ID, затем StartupWMClass и имя executable: точный ID важнее алиаса.
    for (int pass = 0; pass < 3; ++pass) {
        for (GList *item = apps; item; item = item->next) {
            auto *info = G_APP_INFO(item->data);
            if (!G_IS_DESKTOP_APP_INFO(info))
                continue;
            const char *alias = pass == 0   ? g_app_info_get_id(info)
                                : pass == 1 ? g_desktop_app_info_get_startup_wm_class(G_DESKTOP_APP_INFO(info))
                                            : g_app_info_get_executable(info);
            if (!alias || !*alias)
                continue;
            std::string key = pass == 2 ? std::filesystem::path(alias).filename().string() : alias;
            const char *displayName = g_app_info_get_display_name(info);
            char *icon = g_desktop_app_info_get_string(G_DESKTOP_APP_INFO(info), "Icon");
            m_applications.try_emplace(normalized(key), AppIdentity{displayName ? displayName : key, icon ? icon : ""});
            g_free(icon);
        }
    }
    g_list_free_full(apps, g_object_unref);
}

const AppIdentity &AppIdentityCache::lookup(const std::string &appID) {
    if (!m_loaded)
        loadApplications();
    const auto key = normalized(appID);
    if (auto found = m_resolved.find(key); found != m_resolved.end())
        return found->second;
    AppIdentity result{appID.empty() ? "Application" : appID, {}};
    if (auto app = m_applications.find(key); app != m_applications.end()) {
        result.name = app->second.name;
        result.iconPath = findIcon(app->second.iconPath);
    }
    if (result.iconPath.empty())
        result.iconPath = findIcon(appID);
    if (result.iconPath.empty())
        result.iconPath = findIcon("application-x-executable");
    return m_resolved.emplace(key, std::move(result)).first->second;
}

void AppIdentityCache::clear() {
    m_loaded = false;
    m_iconRoots.clear();
    m_iconDirectories.clear();
    m_applications.clear();
    m_resolved.clear();
}
} // namespace hymission

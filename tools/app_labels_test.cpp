#include "app_icon.hpp"
#include "app_label_geometry.hpp"
#include "app_identity.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <glib.h>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
static void check(bool result, const char *message) {
    if (!result)
        throw std::runtime_error(message);
}
static void write(const fs::path &path, const std::string &text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path) << text;
}
static void checkPlacement() {
    using hymission::Rect;
    using hymission::appLabelGeometry;
    const auto normal = appLabelGeometry({100, 100, 300, 200}, {0, 0, 1440, 900}, 48, 120, 20, 6, 8);
    check(normal && normal->icon.y == 276 && normal->text.y == 330, "icon crosses bottom edge; text below");
    check(normal->icon.centerX() == 250 && normal->text.centerX() == 250, "icon and text centered");
    const auto missing = appLabelGeometry({100, 100, 300, 200}, {0, 0, 1440, 900}, 0, 120, 20, 6, 8);
    check(missing && missing->text.y == 306, "missing icon keeps name outside preview");
    for (double scale : {1.0, 1.5, 2.0}) {
        for (const Rect logical : {Rect{0, 0, 1440, 900}, Rect{0, 0, 1080, 1920}, Rect{0, 0, 640, 480}}) {
            const Rect screen{0, 0, logical.width * scale, logical.height * scale};
            for (double x : {-50.0, logical.width / 2 - 150, logical.width - 250}) {
                for (double y : {-50.0, logical.height / 2 - 100, logical.height - 200, logical.height - 80}) {
                    const auto placement = appLabelGeometry({x * scale, y * scale, 300 * scale, 200 * scale}, screen,
                                                            48 * scale, 180 * scale, 20 * scale, 6 * scale, 8 * scale);
                    check(placement.has_value(), "edge placement exists");
                    for (const auto& box : {placement->icon, placement->text})
                        check(box.x >= 8 * scale && box.y >= 8 * scale && box.x + box.width <= screen.width - 8 * scale &&
                              box.y + box.height <= screen.height - 8 * scale, "labels stay inside monitor at all edges/scales");
                    check(placement->icon.centerX() == placement->text.centerX(), "edge clamping preserves alignment");
                }
            }
        }
    }
    check(!appLabelGeometry({2000, 100, 300, 200}, {0, 0, 1440, 900}, 48, 120, 20, 6, 8), "offscreen label hidden");
    check(!appLabelGeometry({0, 0, 100, 100}, {0, 0, 40, 40}, 48, 120, 20, 6, 8), "screen too small");
}
int main(int argc, char **argv) {
    checkPlacement();
    if (argc == 2) {
        hymission::AppIdentityCache cache;
        for (const char *id : {"kitty", "chromium", "org.gnome.Nautilus", "com.mitchellh.ghostty", "unknown-app"}) {
            const auto &app = cache.lookup(id);
            auto *icon = hymission::loadAppIconSurface(app.iconPath, 44);
            std::cout << id << " -> " << app.name << " | " << app.iconPath << " | decoded=" << (icon != nullptr) << '\n';
            if (icon)
                cairo_surface_destroy(icon);
        }
        return 0;
    }
    char *temporary = g_dir_make_tmp("hymission-app-labels-XXXXXX", nullptr);
    check(temporary, "temporary directory");
    const fs::path root(temporary);
    g_free(temporary);
    struct Cleanup {
        fs::path root;
        ~Cleanup() { fs::remove_all(root); }
    } cleanup{root};
    g_setenv("XDG_DATA_HOME", (root / "data").c_str(), TRUE);
    g_setenv("XDG_DATA_DIRS", (root / "system").c_str(), TRUE);
    g_setenv("XDG_CONFIG_HOME", (root / "config").c_str(), TRUE);
    write(root / "config/gtk-3.0/settings.ini", "[Settings]\ngtk-icon-theme-name=Child\n");
    write(root / "data/icons/Child/index.theme", "[Icon Theme]\nName=Child\nDirectories=32x32/apps\nInherits=Parent\n[32x32/apps]\nSize=32\nType=Fixed\n");
    write(root / "data/icons/Parent/index.theme",
          "[Icon Theme]\nName=Parent\nDirectories=scalable/apps\nInherits=Child\n[scalable/apps]\nSize=48\nType=Scalable\n");
    const auto iconPath = root / "data/icons/Parent/scalable/apps/example.svg";
    write(iconPath, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"32\" height=\"16\"><rect width=\"32\" height=\"16\" fill=\"red\"/></svg>");
    write(root / "data/icons/hicolor/index.theme", "[Icon Theme]\nName=Fallback\nDirectories=32x32/apps\n[32x32/apps]\nSize=32\n");
    const auto fallback = root / "data/icons/hicolor/32x32/apps/application-x-executable.svg";
    write(fallback, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" height=\"16\"/>");
    const auto desktop = root / "data/applications/org.example.Editor.desktop";
    write(desktop, "[Desktop Entry]\nType=Application\nName=Редактор\nExec=/bin/true %U\nIcon=example\nStartupWMClass=MyEditor\n");
    write(root / "data/applications/MyEditor.desktop", "[Desktop Entry]\nType=Application\nName=Exact desktop ID\nExec=/bin/false\nIcon=example\n");
    write(root / "data/applications/org.example.Other.desktop",
          "[Desktop Entry]\nType=Application\nName=Other editor\nExec=/bin/echo\nIcon=" + iconPath.string() + "\nStartupWMClass=OtherEditorAlias\n");
    hymission::AppIdentityCache cache;
    check(cache.lookup("othereditoralias").name == "Other editor", "StartupWMClass alias");
    check(cache.lookup("org.example.Other").iconPath == iconPath, "absolute icon path");
    check(cache.lookup("org.example.Editor").name == "Редактор", "desktop ID name");
    check(cache.lookup("ORG.EXAMPLE.EDITOR.desktop").iconPath == iconPath, "casefold and inherited theme");
    check(cache.lookup("MyEditor").name == "Exact desktop ID", "desktop ID takes precedence over StartupWMClass");
    check(cache.lookup("true").name == "Редактор", "executable alias");
    check(cache.lookup("does-not-exist").name == "does-not-exist", "unknown app name");
    check(cache.lookup("does-not-exist").iconPath == fallback, "hicolor generic fallback");
    check(cache.lookup("").name == "Application", "empty app ID");
    write(root / "data/icons/Child/32x32/apps/example.png", "broken-image");
    check(cache.lookup("org.example.Editor").iconPath == iconPath, "lookup stays cached");
    cache.clear();
    check(fs::path(cache.lookup("org.example.Editor").iconPath).extension() == ".png", "clear refreshes theme resolution");
    auto *svg = hymission::loadAppIconSurface(iconPath, 44);
    check(svg && cairo_image_surface_get_width(svg) == 44 && cairo_image_surface_get_height(svg) == 22, "SVG aspect ratio and HiDPI size");
    cairo_surface_destroy(svg);
    check(!hymission::loadAppIconSurface(root / "missing.png", 22), "missing file");
    check(!hymission::loadAppIconSurface(root / "data/icons/Child/32x32/apps/example.png", 22), "corrupt file");
    auto *rgba = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
    *reinterpret_cast<uint32_t *>(cairo_image_surface_get_data(rgba)) = 0x80804020;
    cairo_surface_mark_dirty(rgba);
    const auto png = root / "alpha.png";
    check(cairo_surface_write_to_png(rgba, png.c_str()) == CAIRO_STATUS_SUCCESS, "write alpha fixture");
    cairo_surface_destroy(rgba);
    auto *alpha = hymission::loadAppIconSurface(png, 1);
    check(alpha && *reinterpret_cast<uint32_t *>(cairo_image_surface_get_data(alpha)) == 0x80804020, "premultiplied native ARGB");
    cairo_surface_destroy(alpha);
    std::cout << "Label geometry, screen bounds, application identities, themes, caching and icon decoding passed\n";
}

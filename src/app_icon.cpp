#include "app_icon.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <librsvg/rsvg.h>

namespace hymission {
cairo_surface_t *loadAppIconSurface(const std::string &path, int size) {
    if (path.empty() || size <= 0)
        return nullptr;
    const auto extension = std::filesystem::path(path).extension();
    const bool svg = extension == ".svg" || extension == ".svgz";
    RsvgHandle *handle = nullptr;
    cairo_surface_t *png = nullptr;
    double width = size, height = size;
    if (svg) {
        handle = rsvg_handle_new_from_file(path.c_str(), nullptr);
        if (!handle)
            return nullptr;
        if (!rsvg_handle_get_intrinsic_size_in_pixels(handle, &width, &height) || width <= 0 || height <= 0)
            width = height = size;
    } else {
        png = cairo_image_surface_create_from_png(path.c_str());
        if (cairo_surface_status(png) != CAIRO_STATUS_SUCCESS) {
            cairo_surface_destroy(png);
            return nullptr;
        }
        width = cairo_image_surface_get_width(png);
        height = cairo_image_surface_get_height(png);
    }
    const double factor = size / std::max(width, height);
    const int w = std::max(1, static_cast<int>(std::lround(width * factor)));
    const int h = std::max(1, static_cast<int>(std::lround(height * factor)));
    auto *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    auto *context = cairo_create(surface);
    bool ok = true;
    if (svg) {
        const RsvgRectangle viewport{0, 0, static_cast<double>(w), static_cast<double>(h)};
        ok = rsvg_handle_render_document(handle, context, &viewport, nullptr);
        g_object_unref(handle);
    } else {
        // Cairo сохраняет premultiplied alpha и пропорции PNG при масштабировании.
        cairo_scale(context, w / width, h / height);
        cairo_set_source_surface(context, png, 0, 0);
        cairo_pattern_set_filter(cairo_get_source(context), CAIRO_FILTER_BILINEAR);
        cairo_paint(context);
        cairo_surface_destroy(png);
    }
    ok = ok && cairo_status(context) == CAIRO_STATUS_SUCCESS;
    cairo_destroy(context);
    if (!ok) {
        cairo_surface_destroy(surface);
        return nullptr;
    }
    return surface;
}
} // namespace hymission

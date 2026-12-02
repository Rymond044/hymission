#pragma once
#include <cairo/cairo.h>
#include <string>

namespace hymission {
// Вызывающий освобождает поверхность через cairo_surface_destroy; ошибка даёт nullptr.
cairo_surface_t *loadAppIconSurface(const std::string &path, int size);
} // namespace hymission

#pragma once

#include "mission_layout.hpp"
#include <algorithm>
#include <optional>

namespace hymission {
struct AppLabelGeometry {
    Rect icon;
    Rect text;
};

// Иконка пересекает нижнюю кромку preview, подпись лежит под ней.
// Группа целиком сдвигается у границы своего экрана, сохраняя центрирование.
inline std::optional<AppLabelGeometry> appLabelGeometry(const Rect& preview, const Rect& screen, double iconSize, double textWidth,
                                                       double textHeight, double gap, double margin) {
    if (preview.width <= 0 || preview.height <= 0 || screen.width <= 2 * margin || screen.height <= 2 * margin ||
        iconSize < 0 || textWidth <= 0 || textHeight <= 0 || gap < 0 || margin < 0 ||
        preview.x + preview.width <= screen.x || preview.x >= screen.x + screen.width ||
        preview.y + preview.height <= screen.y || preview.y >= screen.y + screen.height)
        return std::nullopt;
    const double width = std::max(iconSize, textWidth);
    const double height = iconSize + (iconSize > 0 ? gap : 0) + textHeight;
    if (width > screen.width - 2 * margin || height > screen.height - 2 * margin)
        return std::nullopt;
    const double center = std::clamp(preview.centerX(), screen.x + margin + width / 2, screen.x + screen.width - margin - width / 2);
    const double idealTop = preview.y + preview.height + (iconSize > 0 ? -iconSize / 2 : gap);
    const double top = std::clamp(idealTop, screen.y + margin, screen.y + screen.height - margin - height);
    return AppLabelGeometry{
        .icon = {center - iconSize / 2, top, iconSize, iconSize},
        .text = {center - textWidth / 2, top + (iconSize > 0 ? iconSize + gap : 0), textWidth, textHeight},
    };
}
} // namespace hymission

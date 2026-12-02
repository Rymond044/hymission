#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace hymission {
struct AppIdentity {
    std::string name;
    std::string iconPath;
};

// Метаданные и пути к иконкам кэшируются на время одного открытия overview.
class AppIdentityCache {
  public:
    const AppIdentity &lookup(const std::string &appID);
    void clear();

  private:
    void loadApplications();
    void loadTheme(const std::string &theme, std::vector<std::string> &visited);
    std::string findIcon(const std::string &name) const;
    bool m_loaded = false;
    std::vector<std::filesystem::path> m_iconRoots;
    std::vector<std::filesystem::path> m_iconDirectories;
    std::unordered_map<std::string, AppIdentity> m_applications;
    std::unordered_map<std::string, AppIdentity> m_resolved;
};
} // namespace hymission

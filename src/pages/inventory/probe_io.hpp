#pragma once

#include "pages/inventory/inventory.hpp"

#include <string_view>

namespace sysinfo::probe {
namespace fs = std::filesystem;

std::vector<fs::path> entries(const fs::path &path);
std::string text(const fs::path &path);
std::string link_name(const fs::path &path);
bool present(const fs::path &path);
bool numbered(std::string_view name, std::string_view prefix);
std::optional<std::uint64_t> number(const std::string &value);
std::string trim(std::string value);
std::string bytes(std::uint64_t count);
std::string units(std::string value, const char *suffix);
void read_system(Report &report, Topic topic, const fs::path &root);
void read_devices(Report &report, Topic topic, const fs::path &sys);
void read_spi(Report &report, const fs::path &root);
void read_network(Report &report, Topic topic, const fs::path &root);
}  // namespace sysinfo::probe

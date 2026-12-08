#include "pages/inventory/probe_io.hpp"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace sysinfo {

void Record::add(const char *key, std::string value)
{
    if (!value.empty()) fields.push_back({key, std::move(value)});
}

Record &Report::section(std::string title)
{
    return records.emplace_back(Record{std::move(title), {}, {}});
}

Inventory::Inventory(std::filesystem::path root) : root_(std::move(root))
{
}

Report Inventory::read(Topic topic) const
{
    Report report;
    switch (topic) {
        case Topic::overview:
        case Topic::cpu:
        case Topic::memory:
        case Topic::storage:
            probe::read_system(report, topic, root_);
            break;
        case Topic::spi:
            probe::read_spi(report, root_);
            break;
        case Topic::wifi:
        case Topic::ethernet:
        case Topic::bluetooth:
            probe::read_network(report, topic, root_);
            break;
        default:
            probe::read_devices(report, topic, root_ / "sys");
            break;
    }
    auto &records = report.records;
    records.erase(std::remove_if(records.begin(), records.end(), [](const auto &r) { return r.fields.empty(); }),
                  records.end());
    if (records.empty()) {
        report.notice = probe::present(root_ / "sys/class")
                            ? "No information reported for this category."
                            : "Linux hardware information is unavailable in this environment.";
    }
    return report;
}

namespace probe {
std::vector<fs::path> entries(const fs::path &path)
{
    std::vector<fs::path> paths;
    std::error_code error;
    for (fs::directory_iterator it(path, error), end; !error && it != end; it.increment(error))
        paths.push_back(it->path());
    std::sort(paths.begin(), paths.end());
    return paths;
}

std::string trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

std::string text(const fs::path &path)
{
    std::ifstream file(path, std::ios::binary);
    std::string line;
    if (!std::getline(file, line)) return {};
    // Device-tree strings (including compatible lists) are NUL terminated.
    const auto nul = line.find('\0');
    if (nul != std::string::npos) line.resize(nul);
    return trim(std::move(line));
}

std::string link_name(const fs::path &path)
{
    std::error_code error;
    return fs::read_symlink(path, error).filename().string();
}

bool present(const fs::path &path)
{
    std::error_code error;
    return fs::exists(path, error);
}

bool numbered(std::string_view name, std::string_view prefix)
{
    return name.size() > prefix.size() && name.substr(0, prefix.size()) == prefix &&
           name.find_first_not_of("0123456789", prefix.size()) == name.npos;
}

std::optional<std::uint64_t> number(const std::string &value)
{
    std::uint64_t parsed = 0;
    const auto *end      = value.data() + value.size();
    const auto result    = std::from_chars(value.data(), end, parsed);
    if (result.ec != std::errc{} || result.ptr != end) return {};
    return parsed;
}

std::string bytes(std::uint64_t count)
{
    static constexpr const char *suffixes[]{"B", "KiB", "MiB", "GiB", "TiB", "PiB"};
    double amount = static_cast<double>(count);
    size_t index  = 0;
    while (amount >= 1024 && index + 1 < std::size(suffixes)) {
        amount /= 1024;
        ++index;
    }
    std::ostringstream out;
    out << std::fixed << std::setprecision(index && amount < 100 ? 1 : 0) << amount << ' ' << suffixes[index];
    return out.str();
}

std::string units(std::string value, const char *suffix)
{
    return value.empty() ? value : value + suffix;
}
}  // namespace probe
}  // namespace sysinfo

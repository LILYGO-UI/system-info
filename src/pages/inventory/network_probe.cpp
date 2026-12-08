#include "pages/inventory/probe_io.hpp"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <netinet/in.h>

#include <fstream>
#include <map>
#include <memory>
#include <set>

namespace sysinfo::probe {
namespace {
using Addresses = std::multimap<std::string, Field>;

Addresses network_addresses()
{
    Addresses result;
    ifaddrs *head = nullptr;
    if (getifaddrs(&head) != 0) return result;
    std::unique_ptr<ifaddrs, decltype(&freeifaddrs)> guard(head, freeifaddrs);
    for (auto *p = head; p; p = p->ifa_next) {
        if (!p->ifa_addr || !p->ifa_name) continue;
        const auto family = p->ifa_addr->sa_family;
        if (family != AF_INET && family != AF_INET6) continue;
        const void *address =
            family == AF_INET ? static_cast<const void *>(&reinterpret_cast<const sockaddr_in *>(p->ifa_addr)->sin_addr)
                              : &reinterpret_cast<const sockaddr_in6 *>(p->ifa_addr)->sin6_addr;
        char value[INET6_ADDRSTRLEN];
        if (inet_ntop(family, address, value, sizeof(value)))
            result.emplace(p->ifa_name, Field{family == AF_INET ? "IPv4" : "IPv6", value});
    }
    return result;
}

void bluetooth(Report &report, const fs::path &sys)
{
    for (const auto &p : entries(sys / "class/bluetooth")) {
        const auto name = p.filename().string();
        if (!numbered(name, "hci")) continue;
        auto &r = report.section(name);
        r.add("Bluetooth controller", name);
        r.add("Address", text(p / "address"));
        r.add("Name", text(p / "name"));
        r.add("Driver", link_name(p / "device/driver"));
    }
    for (const auto &p : entries(sys / "class/rfkill")) {
        if (text(p / "type") != "bluetooth") continue;
        auto &r = report.section(p.filename().string());
        r.add("Wireless switch", text(p / "name"));
        for (const auto *key : {"soft", "hard"}) {
            const auto value = text(p / key);
            if (value == "0" || value == "1")
                r.add(key[0] == 's' ? "Software switch" : "Hardware switch", value == "1" ? "Blocked" : "Unblocked");
        }
    }
}
}  // namespace

void read_network(Report &report, Topic topic, const fs::path &root)
{
    const auto sys = root / "sys";
    if (topic == Topic::bluetooth) return bluetooth(report, sys);
    std::set<std::string> wireless;
    std::ifstream input(root / "proc/net/wireless");
    std::string line;
    while (std::getline(input, line)) {
        const auto colon = line.find(':');
        if (colon != line.npos) wireless.insert(trim(line.substr(0, colon)));
    }
    const auto addresses = root == "/" ? network_addresses() : Addresses{};
    for (const auto &p : entries(sys / "class/net")) {
        const auto name = p.filename().string();
        const bool wifi = present(p / "wireless") || present(p / "phy80211") || wireless.count(name);
        if (topic == Topic::wifi ? !wifi : (wifi || text(p / "type") != "1" || !present(p / "device"))) continue;
        auto &r = report.section(name);
        r.add("Interface", name);
        const auto state = text(p / "operstate");
        r.add("Interface state", state == "up" ? "Up" : state == "down" ? "Down" : state);
        r.add("MAC address", text(p / "address"));
        const auto range = addresses.equal_range(name);
        for (auto it = range.first; it != range.second; ++it) r.fields.push_back(it->second);
        r.add("Driver", link_name(p / "device/driver"));
        r.add("MTU", units(text(p / "mtu"), " B"));
        if (!wifi) {
            const auto speed = number(text(p / "speed"));
            if (speed && *speed > 0 && *speed != UINT32_MAX) r.add("Link speed", std::to_string(*speed) + " Mbit/s");
        }
    }
}
}  // namespace sysinfo::probe

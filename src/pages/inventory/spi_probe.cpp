#include "pages/inventory/probe_io.hpp"

#include <fstream>
#include <map>
#include <set>

namespace sysinfo::probe {
namespace {
enum class Board { other, cm0, k230 };

std::vector<std::string> dt_strings(const fs::path &path)
{
    std::vector<std::string> values;
    std::ifstream file(path, std::ios::binary);
    std::string value;
    while (std::getline(file, value, '\0')) values.push_back(trim(value));
    return values;
}

Board radio_board(const fs::path &root)
{
    auto tree = root / "sys/firmware/devicetree/base";
    if (!present(tree)) tree = root / "proc/device-tree";
    if (text(tree / "gpio-keys/label") == "T-DisplayCM0 buttons" &&
        text(tree / "sound/simple-audio-card,name") == "CM0-ES8389")
        return Board::cm0;
    const auto model = text(tree / "model");
    for (const auto &id : dt_strings(tree / "compatible")) {
        if ((id == "canaan,canmv-k230" && model == "Canaan CanMV-K230 with RM69A10 OLED") ||
            (id == "lilygo,t-display-k230-hdmi" && model == "LILYGO T-Display-K230 HDMI"))
            return Board::k230;
    }
    return Board::other;
}

// Normalize only exact chip names. A generic spidev or dh2228fv binding identifies the port, not its occupant.
std::string chip_model(std::string id)
{
    for (char &c : id)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    for (const char *chip :
         {"LR2021", "SX1262", "SX1261", "SX1268", "SX1272", "SX1276", "SX1278", "SX1280", "LR1110", "LR1120"})
        if (id == chip) return id;
    return {};
}

// The returned address is BUS.CS, shared by the spiBUS.CS and spidevBUS.CS interfaces.
std::string address(const std::string &name, const std::string &prefix)
{
    const auto dot = name.find('.');
    if (dot == name.npos || !numbered(name.substr(0, dot), prefix) || !numbered(name.substr(dot + 1), "")) return {};
    return name.substr(prefix.size());
}

struct Identity {
    std::string model, source;
};
using Identities = std::map<std::string, Identity>;

// The shipped board profiles and the selector's safe_dump output use a block mapping.
// Consume the two radio scalars and the configured snippet directory; ignore nested settings.
void read_profile(const fs::path &path, const char *source, Identities &profiles, fs::path *snippets = nullptr)
{
    std::error_code error;
    if (!fs::is_regular_file(path, error) || fs::file_size(path, error) > 256 * 1024 || error) return;
    std::ifstream file(path);
    std::string line, model, device = "spidev0.0";
    if (!file) return;
    if (snippets) snippets->clear();
    std::string section;
    size_t member_indent = std::string::npos;
    while (std::getline(file, line)) {
        auto comment = line.find('#');
        if (comment != line.npos) line.resize(comment);
        const auto indent  = line.find_first_not_of(' ');
        const auto content = trim(line);
        if (content.empty()) continue;
        if (indent == 0) {
            section       = content;
            member_indent = line.npos;
            continue;
        }
        if (section != "Lora:" && !(snippets && section == "General:")) continue;
        if (member_indent == line.npos) member_indent = indent;
        if (indent != member_indent) continue;
        const auto colon = content.find(':');
        if (colon == content.npos) continue;
        const auto key = trim(content.substr(0, colon));
        if (section == "General:" ? key != "ConfigDirectory" : (key != "Module" && key != "spidev")) continue;
        auto value = trim(content.substr(colon + 1));
        if (value.size() >= 2 && (value.front() == '\'' || value.front() == '"') && value.back() == value.front())
            value = value.substr(1, value.size() - 2);
        if (key == "ConfigDirectory")
            *snippets = value;
        else if (key == "Module")
            model = chip_model(value);
        else
            device = value;
    }
    if (device.rfind("/dev/", 0) == 0) device.erase(0, 5);
    const auto port = address(device, "spidev");
    if (port.empty() || model.empty()) return;
    const auto [it, added] = profiles.emplace(port, Identity{model, source});
    if (!added && model != it->second.model) it->second = {{}, "Meshtastic configuration conflict"};
}

Identities configured_radios(const fs::path &root, Board board)
{
    Identities profiles;
    const auto config = root / "etc/meshtasticd";
    fs::path snippets = "config.d";
    read_profile(config / "config.yaml", "Meshtastic configuration", profiles, &snippets);
    if (!snippets.empty()) {
        const fs::path directory = (fs::path("/etc/meshtasticd") / snippets).lexically_normal();
        for (const auto &p : entries(root / directory.relative_path()))
            if (p.extension() == ".yaml") read_profile(p, "Meshtastic configuration", profiles);
    }
    if (board == Board::k230) {
        // The board selector writes this file after reading the chip signature. A manual profile takes priority.
        Identities runtime;
        read_profile(root / "run/lilygo-k230-meshtasticd/config.yaml", "K230 radio runtime configuration", runtime);
        profiles.merge(runtime);
    }
    return profiles;
}

Identity kernel_identity(const fs::path &p, const std::string &alias)
{
    for (const auto &id : dt_strings(p / "of_node/compatible")) {
        if (id.rfind("semtech,", 0) != 0) continue;
        auto model = chip_model(id.substr(8));
        if (!model.empty()) return {model, "Device tree"};
    }
    if (alias.rfind("spi:", 0) == 0) {
        auto model = chip_model(alias.substr(4));
        if (!model.empty()) return {model, "Kernel device alias"};
    }
    return {chip_model(text(p / "name")), "Kernel device name"};
}

bool generic_port(const std::string &driver, const std::string &alias)
{
    return (driver.empty() || driver == "spidev") &&
           (alias.empty() || alias == "spi:spidev" || alias == "spi:spi-dev" || alias == "spi:dh2228fv");
}
}  // namespace

void read_spi(Report &report, const fs::path &root)
{
    const auto sys      = root / "sys";
    const auto bus      = sys / "bus/spi/devices";
    const auto spidev   = sys / "class/spidev";
    const auto board    = radio_board(root);
    const auto profiles = configured_radios(root, board);
    std::set<std::string> ports;
    for (const auto &p : entries(bus)) ports.insert(address(p.filename().string(), "spi"));
    for (const auto &p : entries(spidev)) ports.insert(address(p.filename().string(), "spidev"));
    for (const auto &profile : profiles)
        if (present(root / "dev" / ("spidev" + profile.first))) ports.insert(profile.first);
    ports.erase("");
    // Keep the documented onboard port visible even when the kernel has not exposed it.
    if (board != Board::other) ports.insert("0.0");

    for (const auto &port : ports) {
        const auto name = "spi" + port;
        const auto dev  = "spidev" + port;
        auto p          = bus / name;
        if (!present(p)) p = spidev / dev / "device";
        const auto driver = link_name(p / "driver"), alias = text(p / "modalias");
        auto identity         = kernel_identity(p, alias);
        const bool generic    = generic_port(driver, alias);
        const bool onboard    = generic && board != Board::other && port == "0.0";
        const auto profile    = profiles.find(port);
        const bool configured = generic && profile != profiles.end();
        if (identity.model.empty() && configured) identity = profile->second;
        const bool radio      = onboard || configured || !identity.model.empty();
        const bool registered = present(p) || present(spidev / dev) || present(root / "dev" / dev);
        auto &r = report.section(radio ? (registered ? "LoRa module · " : "Onboard LoRa interface · ") + name : name);
        if (radio) {
            r.add("Chip model", identity.model.empty() ? "Unconfirmed" : identity.model);
            if (!identity.model.empty() || configured) r.add("Model source", identity.source);
            if (onboard && identity.model.empty())
                r.add("Board support", board == Board::cm0 ? "LR2021" : "SX1262 / LR2021");
            if (!registered) r.add("Interface status", "Not registered");
        }
        const auto dot = port.find('.');
        r.add("Bus", "spi" + port.substr(0, dot));
        r.add("Chip select", port.substr(dot + 1));
        if (present(root / "dev" / dev)) r.add("Device node", "/dev/" + dev);
        r.add("Name", text(p / "name"));
        r.add("Driver", driver);
        r.add("Device alias", alias);
    }
    for (const auto &p : entries(sys / "class/spi_master")) {
        const auto name = p.filename().string();
        if (!numbered(name, "spi")) continue;
        auto &r = report.section(name);
        r.add("Controller", name);
        r.add("Name", text(p / "name"));
        r.add("Driver", link_name(p / "device/driver"));
    }
}
}  // namespace sysinfo::probe

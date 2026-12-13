// Bazarish project (c) 2026
#include "bazarish/CatalogNode.hpp"
#include "bazarish/CatalogStore.hpp"
#include "bazarish/I2p.hpp"
#include "bazarish/Log.hpp"
#include "bazarish/RegistryAnchors.hpp"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <thread>

namespace {

namespace fs = std::filesystem;
using namespace bazarish;

constexpr char kDefaultStateDir[] = "/var/lib/bazarish-catalog";
constexpr char kKeyFile[] = "node.key";
constexpr char kRouterDir[] = "i2p";
constexpr char kDatabaseFile[] = "catalog.db";
constexpr std::chrono::milliseconds kSignalPoll{200};
constexpr std::chrono::seconds kStatusPeriod{600};
constexpr int kUsageError = 2;
constexpr int kMaxPort = 65535;

constexpr char kUsage[]
    = "usage: bazarish-catalog [--sam <host:port>] [--state <dir>]\n"
      "  --sam    reach I2P through this SAM bridge instead of the built-in router;\n"
      "           the node then finds other nodes through trackers alone, without the DHT\n"
      "  --state  where the node key, the catalog and the router keep their files (default %s)\n";

const char* const kOptions[] = {"--sam", "--state"};

std::atomic<bool> gStop{false};

void onSignal(int)
{
    gStop = true;
}

std::uint64_t unixNow()
{
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count());
}

int usage()
{
    std::fprintf(stderr, kUsage, kDefaultStateDir);
    return kUsageError;
}

std::optional<std::map<std::string, std::string>> parseArgs(const int argc, char** argv)
{
    std::map<std::string, std::string> given;
    for (int i = 1; i < argc; i += 2) {
        const std::string name = argv[i];
        if (std::find(std::begin(kOptions), std::end(kOptions), name) == std::end(kOptions) || i + 1 >= argc
            || given.contains(name)) {
            return std::nullopt;
        }
        given[name] = argv[i + 1];
    }
    return given;
}

std::optional<std::pair<std::string, int>> hostPort(const std::string& text)
{
    const std::size_t colon = text.rfind(':');
    if (colon == std::string::npos || colon == 0) {
        return std::nullopt;
    }
    int port = 0;
    const char* const end = text.data() + text.size();
    const auto [last, error] = std::from_chars(text.data() + colon + 1, end, port);
    if (error != std::errc() || last != end || port <= 0 || port > kMaxPort) {
        return std::nullopt;
    }
    return std::make_pair(text.substr(0, colon), port);
}

}  // namespace

int main(int argc, char** argv)
try {
    const std::optional<std::map<std::string, std::string>> given = parseArgs(argc, argv);
    if (!given.has_value()) {
        return usage();
    }
    log::setComponent("catalog");
    i2p::RouterConfig routerConfig;
    if (const auto sam = given->find("--sam"); sam != given->end()) {
        const std::optional<std::pair<std::string, int>> bridge = hostPort(sam->second);
        if (!bridge.has_value()) {
            std::fprintf(stderr, "--sam is <host>:<port>\n");
            return kUsageError;
        }
        routerConfig.backend = i2p::Backend::eSam;
        routerConfig.samHost = bridge->first;
        routerConfig.samControlPort = bridge->second;
    }
    const auto state = given->find("--state");
    const fs::path stateDir(state == given->end() ? kDefaultStateDir : state->second);
    fs::create_directories(stateDir);

    catalog::NodeConfig config = catalog::loadOrMakeNodeKeys(stateDir / kKeyFile);
    config.trackers = catalog::builtInTrackers();
    catalog::CatalogStore store(stateDir / kDatabaseFile, registry::builtInRoot());

    routerConfig.dataDir = stateDir / kRouterDir;
    routerConfig.role = i2p::Role::eServer;
    i2p::Router router(routerConfig);
    catalog::CatalogNode node(router, store, config, unixNow);

    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    log::info("catalog: node {} holds {} listings", node.address(), store.count());
    auto nextStatus = std::chrono::steady_clock::now() + kStatusPeriod;
    while (!gStop) {
        std::this_thread::sleep_for(kSignalPoll);
        if (std::chrono::steady_clock::now() >= nextStatus) {
            log::info("catalog: {} listings, {} known nodes, {}", store.count(),
                store.peers(catalog::kMaxPeers, unixNow()).size(), node.ready() ? "ready" : "not ready");
            nextStatus += kStatusPeriod;
        }
    }
    node.stop();
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "bazarish-catalog: %s\n", error.what());
    return 1;
}

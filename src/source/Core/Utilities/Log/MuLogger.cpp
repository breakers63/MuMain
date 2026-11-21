#include "stdafx.h"

#include "MuLogger.h"

#include <array>
#include <mutex>
#include <unordered_map>
#include <vector>

#include <spdlog/sinks/dist_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>

namespace mu::log
{
namespace
{
constexpr std::array<const char*, 11> kLoggerNames = {"core",  "network",  "render", "data",     "gameplay", "ui",
                                                      "audio", "platform", "dotnet", "gameshop", "scenes"};

struct LoggerState
{
    std::mutex mutex;
    std::unordered_map<std::string, std::shared_ptr<spdlog::logger>> loggers;
    std::shared_ptr<spdlog::sinks::dist_sink_mt> sink = std::make_shared<spdlog::sinks::dist_sink_mt>();
    bool sinksInitialized = false;
    bool explicitlyInitialized = false;
    bool shuttingDown = false;
    std::shared_ptr<spdlog::logger> shutdownLogger = std::make_shared<spdlog::logger>("shutdown", sink);
};

LoggerState& State()
{
    // Global destructors may still log after Shutdown and after function-local
    // static destruction. Keep this small registry alive until process exit.
    static LoggerState* state = new LoggerState();
    return *state;
}

std::shared_ptr<spdlog::logger> CreateLogger(LoggerState& state, const std::string& name)
{
    auto logger = std::make_shared<spdlog::logger>(name, state.sink);
    logger->set_level(spdlog::level::info);
    logger->flush_on(spdlog::level::err);
    spdlog::register_logger(logger);
    state.loggers.emplace(name, logger);
    return logger;
}

void ConfigureSinks(LoggerState& state, const std::filesystem::path& directory)
{
    std::vector<spdlog::sink_ptr> sinks;
    sinks.push_back(std::make_shared<spdlog::sinks::rotating_file_sink_mt>((directory / "MuError.log").string(),
                                                                           5 * 1024 * 1024, 3));
    state.sink->flush();
    state.sink->set_sinks(std::move(sinks));
    state.sinksInitialized = true;
}
} // namespace

void Init(const std::filesystem::path& logDirectory)
{
    LoggerState& state = State();
    std::lock_guard lock(state.mutex);
    if (state.explicitlyInitialized)
        return;

    state.shuttingDown = false;

    const std::filesystem::path directory = logDirectory.empty() ? std::filesystem::current_path() : logDirectory;
    std::error_code error;
    std::filesystem::create_directories(directory, error);

    ConfigureSinks(state, directory);

    for (const char* name : kLoggerNames)
    {
        if (!state.loggers.contains(name))
            CreateLogger(state, name);
    }

    state.explicitlyInitialized = true;
}

void Shutdown()
{
    LoggerState& state = State();
    std::lock_guard lock(state.mutex);
    state.shuttingDown = true;
    for (auto& entry : state.loggers)
        entry.second->flush();
    state.loggers.clear();
    state.sink->set_sinks({});
    spdlog::shutdown();
    state.sinksInitialized = false;
    state.explicitlyInitialized = false;
}

std::shared_ptr<spdlog::logger> Get(const std::string& name)
{
    LoggerState& state = State();
    std::lock_guard lock(state.mutex);
    if (state.shuttingDown)
        return state.shutdownLogger;
    if (!state.sinksInitialized)
        ConfigureSinks(state, std::filesystem::current_path());

    const auto found = state.loggers.find(name);
    return found != state.loggers.end() ? found->second : CreateLogger(state, name);
}
} // namespace mu::log

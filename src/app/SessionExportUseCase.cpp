#include "padsmith/app/SessionExportUseCase.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

#include <nlohmann/json.hpp>

#include "padsmith/app/ExportManifestBuilder.h"

namespace padsmith::app
{
namespace
{
constexpr size_t kMaxExportHistoryEntries = 100;
constexpr int kExportIndexSchemaVersion = 1;

bool areDigits(const std::string& s, const std::initializer_list<size_t>& positions)
{
    for (const size_t pos : positions)
    {
        if (pos >= s.size())
        {
            return false;
        }
        const char c = s[pos];
        if (c < '0' || c > '9')
        {
            return false;
        }
    }
    return true;
}

bool isValidHistoryEntry(const nlohmann::json& item)
{
    if (!item.is_object())
    {
        return false;
    }
    const std::string exportId = item.value("exportId", "");
    const std::string exportName = item.value("exportName", "");
    const std::string kitId = item.value("kitId", "");
    const std::string sessionId = item.value("sessionId", "");
    const std::string createdAtUtc = item.value("createdAtUtc", "");
    const std::string manifestPath = item.value("manifestPath", "");
    const std::string exportDirectory = item.value("exportDirectory", "");
    const int copiedFileCount = item.value("copiedFileCount", -1);
    if (exportId.empty() || exportName.empty() || kitId.empty() || sessionId.empty() || createdAtUtc.empty())
    {
        return false;
    }
    if (manifestPath.empty() || exportDirectory.empty())
    {
        return false;
    }
    if (copiedFileCount < 0)
    {
        return false;
    }
    // Accept either second or millisecond precision UTC timestamps.
    const bool secondPrecision =
        createdAtUtc.size() == 20 && createdAtUtc[4] == '-' && createdAtUtc[7] == '-' &&
        createdAtUtc[10] == 'T' && createdAtUtc[13] == ':' && createdAtUtc[16] == ':' &&
        createdAtUtc[19] == 'Z' &&
        areDigits(createdAtUtc, {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18});
    const bool millisecondPrecision =
        createdAtUtc.size() == 24 && createdAtUtc[4] == '-' && createdAtUtc[7] == '-' &&
        createdAtUtc[10] == 'T' && createdAtUtc[13] == ':' && createdAtUtc[16] == ':' &&
        createdAtUtc[19] == '.' && createdAtUtc[23] == 'Z' &&
        areDigits(createdAtUtc, {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18, 20, 21, 22});
    if (!secondPrecision && !millisecondPrecision)
    {
        return false;
    }
    return true;
}

bool isSupportedExportIndexVersion(const nlohmann::json& root)
{
    if (!root.is_object())
    {
        return false;
    }
    if (!root.contains("version"))
    {
        return true; // Backward-compatible legacy index.
    }
    if (!root["version"].is_number_integer())
    {
        return false;
    }
    const int version = root.value("version", 0);
    return version <= kExportIndexSchemaVersion;
}

bool isNewerHistoryEntry(const ExportHistoryEntry& a, const ExportHistoryEntry& b)
{
    if (a.createdAtUtc != b.createdAtUtc)
    {
        return a.createdAtUtc > b.createdAtUtc;
    }
    return a.exportId > b.exportId;
}

std::string normalizePathString(const std::string& path)
{
    if (path.empty())
    {
        return path;
    }
    std::string normalizedSeparators = path;
    std::replace(normalizedSeparators.begin(), normalizedSeparators.end(), '\\', '/');
    return std::filesystem::path(normalizedSeparators).lexically_normal().string();
}

std::string makePortableIndexPath(
    const std::filesystem::path& path,
    const std::filesystem::path& exportRoot)
{
    const std::filesystem::path normalizedPath = path.lexically_normal();
    const std::filesystem::path normalizedRoot = exportRoot.lexically_normal();
    std::error_code ec;
    const std::filesystem::path rel = std::filesystem::relative(normalizedPath, normalizedRoot, ec);
    if (!ec && !rel.empty())
    {
        return normalizePathString(rel.string());
    }
    return normalizePathString(normalizedPath.string());
}

const models::Kit* findKit(const models::Session& session, const std::string& kitId)
{
    for (const auto& kit : session.kits)
    {
        if (kit.id == kitId)
        {
            return &kit;
        }
    }
    return nullptr;
}

std::string currentUtcIso8601()
{
    const auto now = std::chrono::system_clock::now();
    const auto millisSinceEpoch = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    const long long msPart = millisSinceEpoch.count() % 1000;
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmUtc{};
#if defined(_WIN32)
    gmtime_s(&tmUtc, &t);
#else
    gmtime_r(&t, &tmUtc);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tmUtc, "%Y-%m-%dT%H:%M:%S") << '.' << std::setw(3) << std::setfill('0') << msPart << 'Z';
    return oss.str();
}

std::string deterministicExportId(const std::string& sessionId, const std::string& kitId, const std::string& exportName)
{
    const std::string seed = sessionId + "|" + kitId + "|" + exportName;
    const size_t h = std::hash<std::string>{}(seed);
    std::ostringstream oss;
    oss << "exp-" << std::hex << h;
    return oss.str();
}
} // namespace

std::optional<SessionExportResult> exportSessionKit(
    const models::Session& session,
    const std::string& kitId,
    const std::string& exportName,
    const std::filesystem::path& exportRoot)
{
    const models::Kit* kit = findKit(session, kitId);
    if (kit == nullptr)
    {
        return std::nullopt;
    }

    const auto manifestJson = buildExportManifestJson(session, kitId, exportName);
    if (!manifestJson.has_value())
    {
        return std::nullopt;
    }

    try
    {
        SessionExportResult result;
        result.exportDirectory = exportRoot / exportName;
        const std::filesystem::path samplesDir = result.exportDirectory / "Samples";
        result.manifestPath = result.exportDirectory / "manifest.json";
        result.exportIndexPath = exportRoot / "exports.json";

        std::filesystem::create_directories(samplesDir);

        {
            std::ofstream manifestOut(result.manifestPath, std::ios::binary | std::ios::trunc);
            if (!manifestOut)
            {
                return std::nullopt;
            }
            manifestOut << manifestJson.value();
            manifestOut.flush();
            if (!manifestOut)
            {
                return std::nullopt;
            }
        }

        std::unordered_map<std::string, std::string> sourceByDerived;
        for (const auto& ds : session.derivedSamples)
        {
            sourceByDerived[ds.id] = ds.sourceFileId;
        }
        std::unordered_map<std::string, std::filesystem::path> pathBySource;
        for (const auto& sf : session.sourceFiles)
        {
            pathBySource[sf.id] = sf.path;
        }

        for (const auto& pad : kit->pads)
        {
            if (pad.sampleId.empty())
            {
                continue;
            }
            const auto sourceIdIt = sourceByDerived.find(pad.sampleId);
            if (sourceIdIt == sourceByDerived.end())
            {
                continue;
            }
            const auto srcPathIt = pathBySource.find(sourceIdIt->second);
            if (srcPathIt == pathBySource.end())
            {
                continue;
            }

            const std::filesystem::path src = srcPathIt->second;
            if (!std::filesystem::is_regular_file(src))
            {
                continue;
            }

            const std::string padNum = (pad.index < 10 ? "0" : "") + std::to_string(pad.index);
            const std::filesystem::path dest = samplesDir / ("pad_" + padNum + "_" + src.filename().string());
            std::filesystem::copy_file(src, dest, std::filesystem::copy_options::overwrite_existing);
            ++result.copiedFileCount;
        }

        nlohmann::json indexRoot;
        if (std::filesystem::is_regular_file(result.exportIndexPath))
        {
            std::ifstream in(result.exportIndexPath, std::ios::binary);
            if (in)
            {
                try
                {
                    in >> indexRoot;
                }
                catch (...)
                {
                    indexRoot = nlohmann::json{};
                }
            }
        }
        if (!indexRoot.is_object())
        {
            indexRoot = nlohmann::json::object();
        }
        if (!indexRoot.contains("exports") || !indexRoot["exports"].is_array())
        {
            indexRoot["exports"] = nlohmann::json::array();
        }
        else
        {
            nlohmann::json sanitized = nlohmann::json::array();
            for (const auto& item : indexRoot["exports"])
            {
                if (isValidHistoryEntry(item))
                {
                    sanitized.push_back(item);
                }
            }
            std::sort(
                sanitized.begin(),
                sanitized.end(),
                [](const nlohmann::json& a, const nlohmann::json& b) {
                    const std::string at = a.value("createdAtUtc", "");
                    const std::string bt = b.value("createdAtUtc", "");
                    if (at != bt)
                    {
                        return at > bt;
                    }
                    const std::string aid = a.value("exportId", "");
                    const std::string bid = b.value("exportId", "");
                    return aid > bid;
                });
            std::unordered_set<std::string> seenIds;
            nlohmann::json deduped = nlohmann::json::array();
            for (const auto& item : sanitized)
            {
                const std::string id = item.value("exportId", "");
                if (seenIds.find(id) != seenIds.end())
                {
                    continue;
                }
                seenIds.insert(id);
                deduped.push_back(item);
            }
            indexRoot["exports"] = std::move(deduped);
        }
        indexRoot["version"] = kExportIndexSchemaVersion;

        const std::string exportId = deterministicExportId(session.sessionId, kitId, exportName);
        const nlohmann::json newEntry = nlohmann::json{
            {"exportId", exportId},
            {"exportName", exportName},
            {"kitId", kitId},
            {"sessionId", session.sessionId},
            {"createdAtUtc", currentUtcIso8601()},
            {"manifestPath", makePortableIndexPath(result.manifestPath, exportRoot)},
            {"exportDirectory", makePortableIndexPath(result.exportDirectory, exportRoot)},
            {"copiedFileCount", result.copiedFileCount},
        };

        bool replaced = false;
        for (auto& item : indexRoot["exports"])
        {
            if (!item.is_object())
            {
                continue;
            }
            if (item.value("exportId", "") == exportId)
            {
                item = newEntry;
                replaced = true;
                break;
            }
        }
        if (!replaced)
        {
            indexRoot["exports"].push_back(newEntry);
        }

        std::sort(
            indexRoot["exports"].begin(),
            indexRoot["exports"].end(),
            [](const nlohmann::json& a, const nlohmann::json& b) {
                const std::string at = a.value("createdAtUtc", "");
                const std::string bt = b.value("createdAtUtc", "");
                if (at != bt)
                {
                    return at > bt;
                }
                const std::string aid = a.value("exportId", "");
                const std::string bid = b.value("exportId", "");
                return aid > bid;
            });

        if (indexRoot["exports"].size() > kMaxExportHistoryEntries)
        {
            indexRoot["exports"].erase(
                indexRoot["exports"].begin() + static_cast<nlohmann::json::difference_type>(kMaxExportHistoryEntries),
                indexRoot["exports"].end());
        }

        {
            const std::filesystem::path tmpIndexPath = result.exportIndexPath.string() + ".tmp";
            std::ofstream out(tmpIndexPath, std::ios::binary | std::ios::trunc);
            if (!out)
            {
                return std::nullopt;
            }
            out << indexRoot.dump(2);
            out.flush();
            if (!out)
            {
                std::filesystem::remove(tmpIndexPath);
                return std::nullopt;
            }
            std::error_code renameEc;
            std::filesystem::rename(tmpIndexPath, result.exportIndexPath, renameEc);
            if (renameEc)
            {
                std::filesystem::remove(tmpIndexPath);
                return std::nullopt;
            }
        }

        return result;
    }
    catch (...)
    {
        return std::nullopt;
    }
}

std::vector<ExportHistoryEntry> readExportHistory(const std::filesystem::path& exportRoot)
{
    const std::filesystem::path indexPath = exportRoot / "exports.json";
    if (!std::filesystem::is_regular_file(indexPath))
    {
        return {};
    }

    try
    {
        nlohmann::json root;
        {
            std::ifstream in(indexPath, std::ios::binary);
            if (!in)
            {
                return {};
            }
            in >> root;
        }
        if (!isSupportedExportIndexVersion(root))
        {
            return {};
        }
        if (!root.contains("exports") || !root["exports"].is_array())
        {
            return {};
        }

        std::vector<ExportHistoryEntry> out;
        out.reserve(root["exports"].size());
        for (const auto& item : root["exports"])
        {
            if (!isValidHistoryEntry(item))
            {
                continue;
            }
            ExportHistoryEntry e;
            e.exportId = item.value("exportId", "");
            e.exportName = item.value("exportName", "");
            e.kitId = item.value("kitId", "");
            e.sessionId = item.value("sessionId", "");
            e.createdAtUtc = item.value("createdAtUtc", "");
            e.manifestPath = normalizePathString(item.value("manifestPath", ""));
            e.exportDirectory = normalizePathString(item.value("exportDirectory", ""));
            e.copiedFileCount = item.value("copiedFileCount", 0);
            out.push_back(e);
        }
        std::sort(out.begin(), out.end(), isNewerHistoryEntry);
        std::unordered_set<std::string> seenIds;
        std::vector<ExportHistoryEntry> deduped;
        deduped.reserve(out.size());
        for (const auto& entry : out)
        {
            if (seenIds.find(entry.exportId) != seenIds.end())
            {
                continue;
            }
            seenIds.insert(entry.exportId);
            deduped.push_back(entry);
        }
        if (deduped.size() > kMaxExportHistoryEntries)
        {
            deduped.resize(kMaxExportHistoryEntries);
        }
        out = std::move(deduped);
        return out;
    }
    catch (...)
    {
        return {};
    }
}
} // namespace padsmith::app

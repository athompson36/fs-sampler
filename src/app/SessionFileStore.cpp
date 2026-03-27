#include "padsmith/app/SessionFileStore.h"

#include <fstream>
#include <iterator>
#include <string>

#include "padsmith/models/SessionJson.h"

namespace padsmith::app
{
namespace
{
std::filesystem::path makeTempPath(const std::filesystem::path& destination)
{
    std::filesystem::path tmp = destination;
    tmp += ".tmp";
    return tmp;
}

bool atomicWriteJsonFile(const std::filesystem::path& path, const std::string& json)
{
    try
    {
        const std::filesystem::path parent = path.parent_path();
        if (!parent.empty())
        {
            std::filesystem::create_directories(parent);
        }

        const std::filesystem::path tmpPath = makeTempPath(path);
        {
            std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
            if (!out)
            {
                return false;
            }
            out << json;
            out.flush();
            if (!out)
            {
                std::filesystem::remove(tmpPath);
                return false;
            }
        }

        std::error_code ec;
        std::filesystem::rename(tmpPath, path, ec);
        if (ec)
        {
            std::filesystem::remove(tmpPath);
            return false;
        }
        return true;
    }
    catch (...)
    {
        return false;
    }
}
} // namespace

std::filesystem::path sessionAutosavePath(const std::filesystem::path& mainSessionPath)
{
    std::filesystem::path p = mainSessionPath;
    p += ".autosave";
    return p;
}

bool saveSessionAutosaveAtomic(const std::filesystem::path& mainSessionPath, const models::SessionDto& dto)
{
    try
    {
        const std::string json = models::serializeSessionDtoToJson(dto);
        return atomicWriteJsonFile(sessionAutosavePath(mainSessionPath), json);
    }
    catch (...)
    {
        return false;
    }
}

bool clearSessionAutosave(const std::filesystem::path& mainSessionPath)
{
    try
    {
        const std::filesystem::path ap = sessionAutosavePath(mainSessionPath);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(ap, ec) || ec)
        {
            return true;
        }
        std::filesystem::remove(ap, ec);
        return !ec;
    }
    catch (...)
    {
        return false;
    }
}

bool saveSessionDtoAtomic(const std::filesystem::path& path, const models::SessionDto& dto)
{
    try
    {
        const std::string json = models::serializeSessionDtoToJson(dto);
        if (!atomicWriteJsonFile(path, json))
        {
            return false;
        }
        (void)clearSessionAutosave(path);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

std::optional<models::SessionDto> loadSessionDtoAtomic(const std::filesystem::path& path)
{
    try
    {
        std::error_code ec;
        if (!std::filesystem::is_regular_file(path, ec) || ec)
        {
            return std::nullopt;
        }

        std::ifstream in(path, std::ios::binary);
        if (!in)
        {
            return std::nullopt;
        }

        const std::string content(
            (std::istreambuf_iterator<char>(in)),
            std::istreambuf_iterator<char>());
        return models::deserializeSessionDtoFromJson(content);
    }
    catch (...)
    {
        return std::nullopt;
    }
}

std::optional<models::SessionDto> loadSessionWithRecovery(const std::filesystem::path& mainSessionPath)
{
    std::error_code ec;
    if (std::filesystem::is_regular_file(mainSessionPath, ec) && !ec)
    {
        const auto mainData = loadSessionDtoAtomic(mainSessionPath);
        if (mainData.has_value())
        {
            return mainData;
        }
    }

    const std::filesystem::path autoPath = sessionAutosavePath(mainSessionPath);
    if (!std::filesystem::is_regular_file(autoPath, ec) || ec)
    {
        return std::nullopt;
    }
    return loadSessionDtoAtomic(autoPath);
}
} // namespace padsmith::app

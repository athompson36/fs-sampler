#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <chrono>

#include "padsmith/app/SessionExportUseCase.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::models;
    const auto looksLikeIso8601MillisUtc = [](const std::string& ts) {
        // Expected: YYYY-MM-DDTHH:MM:SS.mmmZ
        return ts.size() == 24 && ts[4] == '-' && ts[7] == '-' && ts[10] == 'T' &&
               ts[13] == ':' && ts[16] == ':' && ts[19] == '.' && ts[23] == 'Z';
    };

    std::error_code ec;
    const std::filesystem::path root = std::filesystem::temp_directory_path() / "padsmith_export_use_case_test";
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root, ec);
    if (ec)
    {
        return 1;
    }

    const std::filesystem::path src1 = root / "source1.wav";
    const std::filesystem::path src2 = root / "source2.wav";
    {
        std::ofstream a(src1);
        std::ofstream b(src2);
        a << "a";
        b << "b";
    }

    Session session = makeDefaultSession("sess-exp", "Session", 44100.0);
    session.sourceFiles.push_back(SourceAudioFile{.id = "src-1", .path = src1.string()});
    session.sourceFiles.push_back(SourceAudioFile{.id = "src-2", .path = src2.string()});
    session.derivedSamples.push_back(DerivedSample{.id = "derived-1", .sourceFileId = "src-1"});
    session.derivedSamples.push_back(DerivedSample{.id = "derived-2", .sourceFileId = "src-2"});

    Kit kit = makeDefaultKit("kit-1", "Kit 1");
    kit.pads[0].sampleId = "derived-1";
    kit.pads[1].sampleId = "derived-2";
    session.kits.push_back(kit);

    const auto missing = exportSessionKit(session, "missing", "ExportA", root);
    if (missing.has_value())
    {
        return 1;
    }

    const auto exported = exportSessionKit(session, "kit-1", "ExportA", root);
    if (!exported.has_value())
    {
        return 1;
    }
    if (exported->copiedFileCount != 2)
    {
        return 1;
    }
    if (!std::filesystem::is_regular_file(exported->manifestPath))
    {
        return 1;
    }
    if (!std::filesystem::is_regular_file(exported->exportIndexPath))
    {
        return 1;
    }

    const std::filesystem::path samplesDir = exported->exportDirectory / "Samples";
    if (!std::filesystem::is_regular_file(samplesDir / "pad_00_source1.wav"))
    {
        return 1;
    }
    if (!std::filesystem::is_regular_file(samplesDir / "pad_01_source2.wav"))
    {
        return 1;
    }

    {
        std::ifstream in(exported->exportIndexPath);
        if (!in)
        {
            return 1;
        }
        const std::string content(
            (std::istreambuf_iterator<char>(in)),
            std::istreambuf_iterator<char>());
        if (content.find("\"exports\"") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"version\": 1") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"exportName\": \"ExportA\"") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"manifestPath\": \"ExportA/manifest.json\"") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"exportDirectory\": \"ExportA\"") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"exportId\": \"exp-") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"createdAtUtc\": \"") == std::string::npos)
        {
            return 1;
        }
        if (content.find("\"copiedFileCount\": 2") == std::string::npos)
        {
            return 1;
        }
        // After first export, only one exportName token should exist.
        if (content.find("\"exportName\"", content.find("\"exportName\"") + 1) != std::string::npos)
        {
            return 1;
        }
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    {
        // Atomic write behavior: stale temp file should not survive a successful export write.
        std::ofstream staleTmp(exported->exportIndexPath.string() + ".tmp");
        staleTmp << "stale";
    }
    const auto exported2 = exportSessionKit(session, "kit-1", "ExportB", root);
    if (!exported2.has_value())
    {
        return 1;
    }
    if (std::filesystem::is_regular_file(exported2->exportIndexPath.string() + ".tmp"))
    {
        return 1;
    }
    {
        std::ifstream in(exported2->exportIndexPath);
        const std::string content(
            (std::istreambuf_iterator<char>(in)),
            std::istreambuf_iterator<char>());
        if (content.find("\"exportName\": \"ExportA\"") == std::string::npos ||
            content.find("\"exportName\": \"ExportB\"") == std::string::npos)
        {
            return 1;
        }
        // Ensure at least two export entries exist.
        const size_t first = content.find("\"exportName\"");
        const size_t second = content.find("\"exportName\"", first + 1);
        if (first == std::string::npos || second == std::string::npos)
        {
            return 1;
        }
        // Newest-first ordering should place ExportB before ExportA.
        if (content.find("\"exportName\": \"ExportB\"") > content.find("\"exportName\": \"ExportA\""))
        {
            return 1;
        }
    }

    {
        const auto history = readExportHistory(root);
        if (history.size() != 2)
        {
            return 1;
        }
        if (history[0].exportName != "ExportB" || history[1].exportName != "ExportA")
        {
            return 1;
        }
        if (history[0].exportId.empty() || history[0].createdAtUtc.empty())
        {
            return 1;
        }
        if (!looksLikeIso8601MillisUtc(history[0].createdAtUtc))
        {
            return 1;
        }
        if (history[0].copiedFileCount != 2)
        {
            return 1;
        }
    }

    // Dedup by exportId: exporting same exportName/kit/session should update, not append.
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    const auto exportedA2 = exportSessionKit(session, "kit-1", "ExportA", root);
    if (!exportedA2.has_value())
    {
        return 1;
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 2)
        {
            return 1;
        }
        if (history[0].exportName != "ExportA")
        {
            return 1;
        }
    }

    // Deterministic ordering for equal timestamps: tie-break by exportId descending.
    const auto tieA = exportSessionKit(session, "kit-1", "TieA", root);
    const auto tieB = exportSessionKit(session, "kit-1", "TieB", root);
    if (!tieA.has_value() || !tieB.has_value())
    {
        return 1;
    }
    {
        const auto history = readExportHistory(root);
        size_t tieAIndex = history.size();
        size_t tieBIndex = history.size();
        for (size_t i = 0; i < history.size(); ++i)
        {
            if (history[i].exportName == "TieA")
            {
                tieAIndex = i;
            }
            if (history[i].exportName == "TieB")
            {
                tieBIndex = i;
            }
        }
        if (tieAIndex == history.size() || tieBIndex == history.size())
        {
            return 1;
        }
        if (!looksLikeIso8601MillisUtc(history[tieAIndex].createdAtUtc))
        {
            return 1;
        }
        if (!looksLikeIso8601MillisUtc(history[tieBIndex].createdAtUtc))
        {
            return 1;
        }
        // If timestamps happen to tie, fallback order must be deterministic by exportId descending.
        if (history[tieAIndex].createdAtUtc == history[tieBIndex].createdAtUtc)
        {
            const bool aShouldComeFirst = history[tieAIndex].exportId > history[tieBIndex].exportId;
            const bool aComesFirst = tieAIndex < tieBIndex;
            if (aShouldComeFirst != aComesFirst)
            {
                return 1;
            }
        }
    }

    // Retention: cap at 100 newest exports.
    for (int i = 0; i < 101; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const auto e = exportSessionKit(session, "kit-1", "Bulk" + std::to_string(i), root);
        if (!e.has_value())
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 100)
        {
            return 1;
        }
        if (history.front().exportName.rfind("Bulk", 0) != 0)
        {
            return 1;
        }
    }

    // Robust parsing: ignore malformed entries, keep valid ones.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "exports": [
    {
      "exportId": "exp-valid-1",
      "exportName": "Valid One",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/a/manifest.json",
      "exportDirectory": "/tmp/a",
      "copiedFileCount": 2
    },
    {
      "exportName": "Missing exportId"
    },
    "not-an-object",
    {
      "exportId": "exp-valid-2",
      "exportName": "Valid Two",
      "kitId": "kit-2",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:11.456Z",
      "manifestPath": "/tmp/b/manifest.json",
      "exportDirectory": "/tmp/b",
      "copiedFileCount": 1
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 2)
        {
            return 1;
        }
        if (history[0].exportId != "exp-valid-2" || history[1].exportId != "exp-valid-1")
        {
            return 1;
        }
    }
    // Read-path ordering: should return newest-first even if file order is unsorted.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-old",
      "exportName": "Old",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/old/manifest.json",
      "exportDirectory": "/tmp/old/",
      "copiedFileCount": 1
    },
    {
      "exportId": "exp-new",
      "exportName": "New",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:11.123Z",
      "manifestPath": "/tmp/new/manifest.json",
      "exportDirectory": "/tmp/new/",
      "copiedFileCount": 2
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 2)
        {
            return 1;
        }
        if (history[0].exportId != "exp-new" || history[1].exportId != "exp-old")
        {
            return 1;
        }
    }
    // Read-path dedup: duplicate exportId entries should collapse to newest one.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-dup-1",
      "exportName": "Older Duplicate",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/dup/old/manifest.json",
      "exportDirectory": "/tmp/dup/old/",
      "copiedFileCount": 1
    },
    {
      "exportId": "exp-dup-1",
      "exportName": "Newer Duplicate",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:11.123Z",
      "manifestPath": "/tmp/dup/new/manifest.json",
      "exportDirectory": "/tmp/dup/new/",
      "copiedFileCount": 2
    },
    {
      "exportId": "exp-unique-1",
      "exportName": "Unique",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:12.123Z",
      "manifestPath": "/tmp/uniq/manifest.json",
      "exportDirectory": "/tmp/uniq/",
      "copiedFileCount": 3
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 2)
        {
            return 1;
        }
        if (history[0].exportId != "exp-unique-1")
        {
            return 1;
        }
        if (history[1].exportId != "exp-dup-1" || history[1].exportName != "Newer Duplicate")
        {
            return 1;
        }
    }
    // Read-path cap: return at most 100 entries even for oversized on-disk index.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << "{\n  \"version\": 1,\n  \"exports\": [\n";
        for (int i = 0; i < 120; ++i)
        {
            out << "    {\n"
                << "      \"exportId\": \"exp-cap-" << i << "\",\n"
                << "      \"exportName\": \"Cap" << i << "\",\n"
                << "      \"kitId\": \"kit-1\",\n"
                << "      \"sessionId\": \"sess-exp\",\n"
                << "      \"createdAtUtc\": \"2026-03-26T18:20:" << (i < 10 ? "0" : "") << i % 60 << ".123Z\",\n"
                << "      \"manifestPath\": \"/tmp/cap/" << i << "/manifest.json\",\n"
                << "      \"exportDirectory\": \"/tmp/cap/" << i << "/\",\n"
                << "      \"copiedFileCount\": 1\n"
                << "    }" << (i == 119 ? "\n" : ",\n");
        }
        out << "  ]\n}\n";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 100)
        {
            return 1;
        }
    }
    // Timestamp validation: non-UTC/non-ISO createdAtUtc should be rejected.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-ts-valid",
      "exportName": "Valid TS",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/ts/valid/manifest.json",
      "exportDirectory": "/tmp/ts/valid/",
      "copiedFileCount": 1
    },
    {
      "exportId": "exp-ts-bad-offset",
      "exportName": "Bad TS Offset",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10+01:00",
      "manifestPath": "/tmp/ts/bad1/manifest.json",
      "exportDirectory": "/tmp/ts/bad1/",
      "copiedFileCount": 1
    },
    {
      "exportId": "exp-ts-bad-shape",
      "exportName": "Bad TS Shape",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "March-26-2026",
      "manifestPath": "/tmp/ts/bad2/manifest.json",
      "exportDirectory": "/tmp/ts/bad2/",
      "copiedFileCount": 1
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 1 || history[0].exportId != "exp-ts-valid")
        {
            return 1;
        }
    }
    // Timestamp validation: punctuation-correct but non-digit components should be rejected.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-ts-digit-valid",
      "exportName": "Digit Valid TS",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/ts/digit-valid/manifest.json",
      "exportDirectory": "/tmp/ts/digit-valid/",
      "copiedFileCount": 1
    },
    {
      "exportId": "exp-ts-digit-bad",
      "exportName": "Digit Bad TS",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-0X-26T18:20:10.123Z",
      "manifestPath": "/tmp/ts/digit-bad/manifest.json",
      "exportDirectory": "/tmp/ts/digit-bad/",
      "copiedFileCount": 1
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 1 || history[0].exportId != "exp-ts-digit-valid")
        {
            return 1;
        }
    }
    // Entry-shape hardening: invalid path/count fields should be filtered out.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-valid-shape",
      "exportName": "Valid Shape",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/a/manifest.json",
      "exportDirectory": "/tmp/a",
      "copiedFileCount": 2
    },
    {
      "exportId": "exp-bad-count",
      "exportName": "Bad Count",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.124Z",
      "manifestPath": "/tmp/b/manifest.json",
      "exportDirectory": "/tmp/b",
      "copiedFileCount": -1
    },
    {
      "exportId": "exp-bad-path",
      "exportName": "Bad Path",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.125Z",
      "manifestPath": "",
      "exportDirectory": "/tmp/c",
      "copiedFileCount": 1
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 1 || history[0].exportId != "exp-valid-shape")
        {
            return 1;
        }
    }
    // Path normalization: manifest/export directory should be lexically normalized on read.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-norm-1",
      "exportName": "Normalize Paths",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "/tmp/a/../b/./manifest.json",
      "exportDirectory": "/tmp/a/../b/./",
      "copiedFileCount": 2
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 1)
        {
            return 1;
        }
        if (history[0].manifestPath != "/tmp/b/manifest.json")
        {
            return 1;
        }
        if (history[0].exportDirectory != "/tmp/b/")
        {
            return 1;
        }
    }
    // Separator normalization: backslashes should be normalized to forward slashes.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-sep-1",
      "exportName": "Normalize Separators",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "\\tmp\\a\\..\\b\\manifest.json",
      "exportDirectory": "\\tmp\\a\\..\\b\\",
      "copiedFileCount": 2
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (history.size() != 1)
        {
            return 1;
        }
        if (history[0].manifestPath != "/tmp/b/manifest.json")
        {
            return 1;
        }
        if (history[0].exportDirectory != "/tmp/b/")
        {
            return 1;
        }
    }

    // Version gating: future schema versions should be ignored safely.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 2,
  "exports": [
    {
      "exportId": "exp-future-1",
      "exportName": "Future One",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:12.999Z",
      "manifestPath": "/tmp/c/manifest.json",
      "exportDirectory": "/tmp/c",
      "copiedFileCount": 3
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    {
        const auto history = readExportHistory(root);
        if (!history.empty())
        {
            return 1;
        }
    }

    // Write-time sanitation: malformed persisted entries should be dropped on next export.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "exports": [
    {
      "exportName": "BadEntryKeepMe"
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    const auto sanitizedWrite = exportSessionKit(session, "kit-1", "SanitizePass", root);
    if (!sanitizedWrite.has_value())
    {
        return 1;
    }
    {
        std::ifstream in(sanitizedWrite->exportIndexPath, std::ios::binary);
        if (!in)
        {
            return 1;
        }
        const std::string content(
            (std::istreambuf_iterator<char>(in)),
            std::istreambuf_iterator<char>());
        if (content.find("BadEntryKeepMe") != std::string::npos)
        {
            return 1;
        }
        if (content.find("\"version\": 1") == std::string::npos)
        {
            return 1;
        }
    }
    // Write-path dedup repair: pre-existing duplicate exportIds should collapse on next export.
    {
        const std::filesystem::path indexPath = root / "exports.json";
        std::ofstream out(indexPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            return 1;
        }
        out << R"JSON(
{
  "version": 1,
  "exports": [
    {
      "exportId": "exp-dup-write-1",
      "exportName": "OldDup",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:10.123Z",
      "manifestPath": "dup/old/manifest.json",
      "exportDirectory": "dup/old",
      "copiedFileCount": 1
    },
    {
      "exportId": "exp-dup-write-1",
      "exportName": "NewDup",
      "kitId": "kit-1",
      "sessionId": "sess-exp",
      "createdAtUtc": "2026-03-26T18:20:11.123Z",
      "manifestPath": "dup/new/manifest.json",
      "exportDirectory": "dup/new",
      "copiedFileCount": 2
    }
  ]
}
)JSON";
        out.flush();
        if (!out)
        {
            return 1;
        }
    }
    const auto dedupRepair = exportSessionKit(session, "kit-1", "DedupRepair", root);
    if (!dedupRepair.has_value())
    {
        return 1;
    }
    {
        const auto history = readExportHistory(root);
        size_t dupCount = 0;
        for (const auto& e : history)
        {
            if (e.exportId == "exp-dup-write-1")
            {
                ++dupCount;
                if (e.exportName != "NewDup")
                {
                    return 1;
                }
            }
        }
        if (dupCount != 1)
        {
            return 1;
        }
    }
    {
        std::ifstream in(dedupRepair->exportIndexPath, std::ios::binary);
        if (!in)
        {
            return 1;
        }
        const std::string content(
            (std::istreambuf_iterator<char>(in)),
            std::istreambuf_iterator<char>());
        size_t count = 0;
        size_t pos = 0;
        const std::string needle = "\"exportId\": \"exp-dup-write-1\"";
        while ((pos = content.find(needle, pos)) != std::string::npos)
        {
            ++count;
            pos += needle.size();
        }
        if (count != 1)
        {
            return 1;
        }
    }

    std::filesystem::remove_all(root, ec);
    return 0;
}

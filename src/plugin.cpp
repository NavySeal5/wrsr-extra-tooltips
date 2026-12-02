#include "tesmio_api.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <intrin.h>

using PrintLeftUnicodeFn = void (__fastcall*)(void*, void*, float, float,
                                               unsigned long,
                                               const wchar_t*, ...);
extern "C" PrintLeftUnicodeFn g_originalPrintLeftUnicode = nullptr;
extern "C" void PrintLeftUnicodeTraceThunk();
extern "C" void ObservePrintLeftUnicode(void* manager, void* font,
                                         float x, float y,
                                         unsigned long color,
                                         const wchar_t* text);

namespace
{
constexpr char kPluginName[] = "Extra Tooltips";
constexpr char kPluginVersion[] = "1.25.0-dev";
constexpr size_t kRichTooltipRva = 0x7E9CC0;
constexpr size_t kBuildingTypeScanSize = 0xBE8;
constexpr size_t kLanguageStringHashCapacity = 8192;
constexpr size_t kDefinitionCacheCapacity = 4096;
constexpr size_t kRichTraceCapacity = 256;
constexpr size_t kRichPrintTraceCapacity = 32;
constexpr ULONG_PTR kConstructionTooltipDrawCallerRva = 0x0033F75D;
const TsmHost* g_host = nullptr;
using RichTooltipFn = void (__fastcall*)(void*, float, float, void*, void*,
                                         void*, unsigned char);
RichTooltipFn g_originalRichTooltip = nullptr;
struct RichTraceRecord
{
    ULONG_PTR callerRva;
    void* buildingTemplate;
    unsigned char draw;
};
RichTraceRecord g_richTraceRecords[kRichTraceCapacity] = {};
SRWLOCK g_richTraceLock = SRWLOCK_INIT;
bool g_richTraceOverflowLogged = false;
struct RichPrintTrace
{
    void* manager;
    void* font;
    float x;
    float y;
    unsigned long color;
    char text[96];
};
thread_local bool g_captureRichPrints = false;
thread_local size_t g_richPrintTraceCount = 0;
thread_local RichPrintTrace g_richPrintTraces[kRichPrintTraceCapacity] = {};
struct TooltipRect
{
    LONG left, top, right, bottom;
};
static_assert(sizeof(TooltipRect) == 16);

constexpr size_t kTooltipPatchCallRva = 0x7F3AAC;
constexpr size_t kVehiclePatchCallRva = 0x802C50;
constexpr size_t kVehicleTooltipRva = 0x7FEE30;
constexpr size_t kVehiclePurchaseDrawCallRva = 0x856A67;
using DrawTooltipPatchFn = void (__fastcall*)(void*, TooltipRect, float, float,
                                              float, float, float, float);
DrawTooltipPatchFn g_originalDrawTooltipPatch = nullptr;
DrawTooltipPatchFn g_originalDrawVehiclePatch = nullptr;
using VehicleTooltipFn = float (__fastcall*)(void*, float, float, const void*,
                                             int, bool, bool, TooltipRect*);
VehicleTooltipFn g_originalVehicleTooltip = nullptr;
constexpr int kCompanionPadding = 10;
constexpr int kCompanionRowHeight = 16;

struct CompanionLayout
{
    char text[768] = {};
    char* lines[12] = {};
    unsigned count = 0;
    int width = 0;
    int height = 0;
    TooltipRect bounds = {};
    const char* side = "left";
    bool drewBackground = false;
};
thread_local CompanionLayout* g_activeCompanion = nullptr;
using GetStringFn = const wchar_t* (__fastcall*)(void*, int);
GetStringFn g_originalGetString = nullptr;
volatile LONG64 g_languageStringKeys[kLanguageStringHashCapacity] = {};
volatile LONG g_languageStringOverflowLogged = 0;

struct DefinitionRows
{
    char path[256];
    char rows[768];
    bool loaded;
};
DefinitionRows g_definitionCache[kDefinitionCacheCapacity] = {};
SRWLOCK g_definitionCacheLock = SRWLOCK_INIT;

void Log(const char* format, ...)
{
    if (!g_host || !g_host->log || !format)
        return;

    va_list args;
    va_start(args, format);
    char message[512] = {};
    _vsnprintf_s(message, sizeof(message), _TRUNCATE, format, args);
    va_end(args);
    g_host->log("extended_tooltips  %s", message);
}

void FormatLanguageText(const wchar_t* text, char* output, size_t capacity)
{
    if (!output || capacity == 0)
        return;
    output[0] = '\0';
    if (!text || !g_host || !g_host->readablePtr ||
        !g_host->readablePtr(text, sizeof(wchar_t)))
        return;

    size_t used = 0;
    for (size_t i = 0; text[i] && used + 1 < capacity && i < 80; ++i)
    {
        const wchar_t value = text[i];
        if (value >= 32 && value <= 126)
            output[used++] = static_cast<char>(value);
        else if (value == L'\t' || value == L'\r' || value == L'\n')
            output[used++] = ' ';
        else
            output[used++] = '?';
    }
    output[used] = '\0';
}

bool ReadExpectedRichTooltip(void* target, unsigned char* expected,
                             size_t expectedSize)
{
    static const unsigned char kNativePrologue[] = {
        0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54,
        0x41, 0x55, 0x41, 0x56, 0x41, 0x57,
        0x48, 0x8D, 0xAC, 0x24, 0x58, 0xED, 0xFF, 0xFF
    };
    static const unsigned char kJumpPrefix[] = {
        0xFF, 0x25, 0x00, 0x00, 0x00, 0x00
    };

    if (!target || !expected || !g_host || !g_host->readablePtr ||
        expectedSize < sizeof(kNativePrologue) ||
        !g_host->readablePtr(target, expectedSize))
        return false;

    const unsigned char* code = static_cast<const unsigned char*>(target);
    if (memcmp(code, kNativePrologue, sizeof(kNativePrologue)) == 0)
    {
        memcpy(expected, kNativePrologue, sizeof(kNativePrologue));
        return true;
    }

    // Construction Market Estimate already owns this function on the local
    // setup. Its 14-byte jump stub is position independent, so the loader can
    // place our trampoline in front of it and preserve its call to vanilla.
    if (memcmp(code, kJumpPrefix, sizeof(kJumpPrefix)) != 0 ||
        expectedSize < 14)
        return false;

    void* previousDetour = nullptr;
    memcpy(&previousDetour, code + sizeof(kJumpPrefix), sizeof(previousDetour));
    if (!previousDetour)
        return false;

    HMODULE ownerModule = nullptr;
    if (!GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(previousDetour), &ownerModule))
        return false;

    char modulePath[MAX_PATH] = {};
    if (!GetModuleFileNameA(ownerModule, modulePath,
                            static_cast<DWORD>(sizeof(modulePath))))
        return false;
    const char* moduleName = strrchr(modulePath, '\\');
    moduleName = moduleName ? moduleName + 1 : modulePath;
    if (_stricmp(moduleName, "ConstructionMarketEstimate.dll") != 0)
        return false;

    memcpy(expected, code, 14);
    return true;
}

bool IsIdentifierByte(unsigned char value)
{
    return (value >= 'a' && value <= 'z') ||
           (value >= 'A' && value <= 'Z') ||
           (value >= '0' && value <= '9') || value == '_' ||
           value == '-' || value == '.' || value == '/';
}

void FindTemplateNameHints(void* buildingTemplate, char* output,
                           size_t capacity)
{
    if (!output || capacity < 2)
        return;
    output[0] = '\0';
    if (!buildingTemplate || !g_host || !g_host->readablePtr ||
        !g_host->readablePtr(buildingTemplate, kBuildingTypeScanSize))
    {
        strcpy_s(output, capacity, "<unreadable>");
        return;
    }

    const unsigned char* bytes =
        static_cast<const unsigned char*>(buildingTemplate);
    size_t used = 0;
    int found = 0;
    for (size_t start = 0; start < kBuildingTypeScanSize && found < 6;)
    {
        if (!((bytes[start] >= 'a' && bytes[start] <= 'z') ||
              (bytes[start] >= 'A' && bytes[start] <= 'Z')))
        {
            ++start;
            continue;
        }

        size_t end = start;
        bool hasLowercase = false;
        bool hasSeparator = false;
        while (end < kBuildingTypeScanSize && IsIdentifierByte(bytes[end]))
        {
            if (bytes[end] >= 'a' && bytes[end] <= 'z')
                hasLowercase = true;
            if (bytes[end] == '_' || bytes[end] == '-' ||
                bytes[end] == '.' || bytes[end] == '/')
                hasSeparator = true;
            ++end;
        }

        const size_t length = end - start;
        if (length >= 5 && length <= 80 &&
            end < kBuildingTypeScanSize && bytes[end] == 0 &&
            hasLowercase && hasSeparator)
        {
            const int wrote = _snprintf_s(
                output + used, capacity - used, _TRUNCATE,
                "%s%X:%.*s", found ? "," : "",
                static_cast<unsigned>(start), static_cast<int>(length),
                reinterpret_cast<const char*>(bytes + start));
            if (wrote > 0)
            {
                used += static_cast<size_t>(wrote);
                ++found;
                if (used + 1 >= capacity)
                    break;
            }
        }
        start = end > start ? end + 1 : start + 1;
    }

    if (!found)
        strcpy_s(output, capacity, "<none>");
}

bool FindDefinitionPath(void* buildingTemplate, char* output,
                        size_t capacity)
{
    if (!output || capacity < 2 || !buildingTemplate || !g_host ||
        !g_host->readablePtr ||
        !g_host->readablePtr(buildingTemplate, kBuildingTypeScanSize))
        return false;
    output[0] = '\0';

    const unsigned char* bytes =
        static_cast<const unsigned char*>(buildingTemplate);
    int bestScore = 0;
    for (size_t start = 0; start < kBuildingTypeScanSize; ++start)
    {
        const unsigned char first = bytes[start];
        if (!((first >= 'a' && first <= 'z') ||
              (first >= 'A' && first <= 'Z') ||
              (first >= '0' && first <= '9')))
            continue;
        size_t end = start;
        while (end < kBuildingTypeScanSize && IsIdentifierByte(bytes[end]))
            ++end;
        const size_t length = end - start;
        if (length < 8 || length >= capacity || end >= kBuildingTypeScanSize ||
            bytes[end] != 0)
            continue;
        const char* candidate = reinterpret_cast<const char*>(bytes + start);
        if (length < 4 || strcmp(candidate + length - 4, ".ini") != 0 ||
            !strchr(candidate, '/'))
            continue;
        if (strstr(candidate, ".."))
            continue;

        int score = 1;
        if (_strnicmp(candidate, "workshop_subscribed/", 20) == 0 ||
            _strnicmp(candidate, "workshop_wip/", 13) == 0)
            score = 110;
        else if (_strnicmp(candidate, "buildings_types/", 15) == 0)
            score = 100;
        else if (_strnicmp(candidate, "dlc", 3) == 0 &&
                 strstr(candidate, "/buildings/") != nullptr)
            score = 95;
        else if (_strnicmp(candidate, "cwc/buildings/", 13) == 0 ||
                 _strnicmp(candidate, "community/buildings/", 19) == 0)
            score = 95;
        else if (strstr(candidate, "/buildings/") != nullptr)
            score = 80;
        if (score > bestScore)
        {
            memcpy(output, candidate, length);
            output[length] = '\0';
            bestScore = score;
        }
    }

    if (bestScore)
        return true;

    // DLC templates can store an asset ID and only the file name.
    // Build the usual definition path from those IDs when no full path is present.
    char assetId[96] = {};
    size_t idLength = 0;
    while (idLength + 1 < sizeof(assetId) &&
           idLength < kBuildingTypeScanSize && bytes[idLength] &&
           IsIdentifierByte(bytes[idLength]))
    {
        assetId[idLength] = static_cast<char>(bytes[idLength]);
        ++idLength;
    }
    if (idLength < 3 || strchr(assetId, '/'))
        return false;

    if ((_strnicmp(assetId, "DLC", 3) == 0 &&
         assetId[3] >= '0' && assetId[3] <= '9' && assetId[4] == '_') ||
        (_strnicmp(assetId, "dlc", 3) == 0 &&
         assetId[3] >= '0' && assetId[3] <= '9' && assetId[4] == '_'))
    {
        const int wrote = _snprintf_s(
            output, capacity, _TRUNCATE, "dlc%c/buildings/%s/building.ini",
            assetId[3], assetId + 5);
        return wrote > 0;
    }
    if (_strnicmp(assetId, "CWC_", 4) == 0)
    {
        const int wrote = _snprintf_s(
            output, capacity, _TRUNCATE, "cwc/buildings/%s/building.ini",
            assetId + 4);
        return wrote > 0;
    }
    if (_strnicmp(assetId, "COMMUNITY_", 10) == 0)
    {
        const int wrote = _snprintf_s(
            output, capacity, _TRUNCATE, "community/buildings/%s/building.ini",
            assetId + 10);
        return wrote > 0;
    }
    const int wrote = _snprintf_s(output, capacity, _TRUNCATE,
                                  "buildings_types/%s.ini", assetId);
    return wrote > 0;
}

bool IsPrefix(const char* value, const char* prefix)
{
    return strncmp(value, prefix, strlen(prefix)) == 0;
}

void AppendRow(char* output, size_t capacity, const char* format, ...)
{
    const size_t used = strlen(output);
    if (used >= capacity - 1)
        return;
    va_list args;
    va_start(args, format);
    _vsnprintf_s(output + used, capacity - used, _TRUNCATE, format, args);
    va_end(args);
}

bool FirstRichTooltipTrace(ULONG_PTR callerRva, void* buildingTemplate,
                           unsigned char draw)
{
    AcquireSRWLockExclusive(&g_richTraceLock);
    for (size_t i = 0; i < kRichTraceCapacity; ++i)
    {
        const RichTraceRecord& record = g_richTraceRecords[i];
        if (record.callerRva == callerRva &&
            record.buildingTemplate == buildingTemplate &&
            record.draw == draw)
        {
            ReleaseSRWLockExclusive(&g_richTraceLock);
            return false;
        }
        if (record.callerRva == 0)
        {
            g_richTraceRecords[i] = {callerRva, buildingTemplate, draw};
            ReleaseSRWLockExclusive(&g_richTraceLock);
            return true;
        }
    }
    if (!g_richTraceOverflowLogged)
    {
        g_richTraceOverflowLogged = true;
        Log("rich-tooltip trace reached its %u unique item and caller limit",
            static_cast<unsigned>(kRichTraceCapacity));
    }
    ReleaseSRWLockExclusive(&g_richTraceLock);
    return false;
}

FILE* OpenSubscribedDefinition(const char* path)
{
    constexpr char prefix[] = "workshop_subscribed/";
    if (_strnicmp(path, prefix, sizeof(prefix) - 1) != 0)
        return nullptr;

    const char* itemPath = path + sizeof(prefix) - 1;
    const size_t idLength = strspn(itemPath, "0123456789");
    if (!idLength || itemPath[idLength] != '/' ||
        !itemPath[idLength + 1] || itemPath[idLength + 1] == '/' ||
        strspn(itemPath, "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_./-") !=
            strlen(itemPath) || strstr(itemPath, ".."))
        return nullptr;

    // Steam stores subscriptions next to the common folder in this library.
    wchar_t gameDirectory[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, gameDirectory,
                                           _countof(gameDirectory));
    if (!length || length >= _countof(gameDirectory))
        return nullptr;
    wchar_t* filename = wcsrchr(gameDirectory, L'\\');
    if (!filename)
        return nullptr;
    *filename = L'\0';

    wchar_t workshopPath[MAX_PATH] = {};
    if (_snwprintf_s(workshopPath, _countof(workshopPath), _TRUNCATE,
                     L"%ls\\..\\..\\workshop\\content\\784150\\%hs",
                     gameDirectory, itemPath) < 0)
        return nullptr;

    FILE* file = nullptr;
    if (_wfopen_s(&file, workshopPath, L"rb") != 0)
        return nullptr;
    Log("building definition opened from Steam Workshop: %s", path);
    return file;
}

void LoadDefinitionRows(DefinitionRows* entry)
{
    if (!entry || entry->loaded)
        return;
    entry->loaded = true;

    char virtualPath[320] = {};
    if (_snprintf_s(virtualPath, sizeof(virtualPath), _TRUNCATE,
                    "media_soviet/%s", entry->path) < 0)
        return;
    FILE* file = nullptr;
    if (fopen_s(&file, virtualPath, "rb") != 0)
        file = OpenSubscribedDefinition(entry->path);
    if (!file)
    {
        strcpy_s(entry->rows, "definition unavailable");
        return;
    }

    bool isWaterPump = false;
    bool regularVisits = false;
    bool nonBlocking = false;
    bool hasLoading = false;
    bool hasUnloading = false;
    double loading = 0.0;
    double unloading = 0.0;
    double engineSpeed = 0.0;
    double wagonLimit = 0.0;
    unsigned inlets = 0;
    unsigned outlets = 0;
    bool hasWagonLimit = false;
    char attractionTypes[8][48] = {};
    double attractionCooldowns[8] = {};
    unsigned attractionCount = 0;
    char line[1024] = {};
    size_t total = 0;
    while (total < 512 * 1024 && fgets(line, sizeof(line), file))
    {
        total += strlen(line);
        char* cursor = line;
        while (*cursor && isspace(static_cast<unsigned char>(*cursor)))
            ++cursor;
        if (*cursor != '$')
            continue;
        char* keyEnd = cursor;
        while (*keyEnd && !isspace(static_cast<unsigned char>(*keyEnd)))
            ++keyEnd;
        char saved = *keyEnd;
        *keyEnd = '\0';
        char* value = saved ? keyEnd + 1 : keyEnd;
        while (*value && isspace(static_cast<unsigned char>(*value)))
            ++value;
        char* valueEnd = value + strlen(value);
        while (valueEnd > value && isspace(static_cast<unsigned char>(valueEnd[-1])))
            *--valueEnd = '\0';

        if (strcmp(cursor, "$TYPE_WATER_PUMP") == 0)
            isWaterPump = true;
        else if (strcmp(cursor, "$ATTRACTIVE_USE_FORGOT_EVEN_MATCH") == 0)
            regularVisits = true;
        else if (IsPrefix(cursor, "$ATTRACTIVE_TYPE_") && *value &&
                 attractionCount < _countof(attractionTypes))
        {
            const char* type = cursor + strlen("$ATTRACTIVE_TYPE_");
            strncpy_s(attractionTypes[attractionCount], type, _TRUNCATE);
            attractionCooldowns[attractionCount] = strtod(value, nullptr);
            ++attractionCount;
        }
        else if (strcmp(cursor, "$VEHICLE_LOADING_FACTOR") == 0 && *value)
        {
            loading = strtod(value, nullptr);
            hasLoading = true;
        }
        else if (strcmp(cursor, "$VEHICLE_UNLOADING_FACTOR") == 0 && *value)
        {
            unloading = strtod(value, nullptr);
            hasUnloading = true;
        }
        else if (strcmp(cursor, "$VEHICLE_UNLOADINGLOADING_MAXVAGONS") == 0 && *value)
        {
            wagonLimit = strtod(value, nullptr);
            hasWagonLimit = true;
        }
        else if (strcmp(cursor, "$STATION_NOT_BLOCK") == 0)
            nonBlocking = true;
        else if (strcmp(cursor, "$ENGINE_SPEED") == 0 && *value)
            engineSpeed = strtod(value, nullptr);
        else if (strcmp(cursor, "$CONNECTION_WATERPIPE_INPUT") == 0)
            ++inlets;
        else if (strcmp(cursor, "$CONNECTION_WATERPIPE_OUTPUT") == 0)
            ++outlets;
    }
    fclose(file);

    for (unsigned i = 0; i < attractionCount; ++i)
    {
        if (attractionCount == 1)
            AppendRow(entry->rows, sizeof(entry->rows),
                      "Base cooldown: %.3g; ", attractionCooldowns[i]);
        else
            AppendRow(entry->rows, sizeof(entry->rows),
                      "Base cooldown (%s): %.3g; ", attractionTypes[i],
                      attractionCooldowns[i]);
    }
    if (regularVisits && attractionCount)
        AppendRow(entry->rows, sizeof(entry->rows),
                  "Applies to regular visits; ");
    if (hasLoading)
        AppendRow(entry->rows, sizeof(entry->rows), u8"Loading: %.3g\u00D7; ", loading);
    if (hasUnloading)
        AppendRow(entry->rows, sizeof(entry->rows), u8"Unloading: %.3g\u00D7; ", unloading);
    if (nonBlocking)
        AppendRow(entry->rows, sizeof(entry->rows), "Non-blocking road access; ");
    if (hasWagonLimit)
        AppendRow(entry->rows, sizeof(entry->rows), "Wagons at once: %.0f; ", wagonLimit);
    if (isWaterPump && std::isfinite(engineSpeed) && engineSpeed > 0)
    {
        constexpr double flowPerBar = 24.0;
        constexpr double largePipeCapacity = 127.23;
        if (inlets && outlets)
        {
            // Estimate flow with large pipes, adequate supply, and no elevation difference.
            const double pumpFlow = (engineSpeed / 10.0) * flowPerBar;
            const double pipeFlow = std::min(inlets, outlets) * largePipeCapacity;
            AppendRow(entry->rows, sizeof(entry->rows),
                      u8"Max flow (large pipes): ~%.0f m\u00B3/day; ",
                      std::min(pumpFlow, pipeFlow));
        }
        AppendRow(entry->rows, sizeof(entry->rows),
                  "Water connections: %u in, %u out; ", inlets, outlets);
    }
    if (!entry->rows[0])
        strcpy_s(entry->rows, "no supported fields");
    size_t length = strlen(entry->rows);
    if (length >= 2 && entry->rows[length - 2] == ';')
        entry->rows[length - 2] = '\0';
}

const char* GetDefinitionRows(const char* path)
{
    if (!path || !*path)
        return nullptr;
    AcquireSRWLockExclusive(&g_definitionCacheLock);
    DefinitionRows* empty = nullptr;
    for (size_t i = 0; i < kDefinitionCacheCapacity; ++i)
    {
        DefinitionRows* entry = &g_definitionCache[i];
        if (entry->path[0] && strcmp(entry->path, path) == 0)
        {
            LoadDefinitionRows(entry);
            ReleaseSRWLockExclusive(&g_definitionCacheLock);
            return entry->rows;
        }
        if (!entry->path[0] && !empty)
            empty = entry;
    }
    if (empty)
    {
        strcpy_s(empty->path, path);
        LoadDefinitionRows(empty);
        ReleaseSRWLockExclusive(&g_definitionCacheLock);
        return empty->rows;
    }
    ReleaseSRWLockExclusive(&g_definitionCacheLock);
    return nullptr;
}

void PrepareCompanionRows(CompanionLayout& layout, const char* rows)
{
    if (!rows || !*rows || strcmp(rows, "no supported fields") == 0 ||
        strcmp(rows, "definition unavailable") == 0 || !g_originalPrintLeftUnicode)
        return;

    strcpy_s(layout.text, rows);
    char* context = nullptr;
    size_t widestRow = 0;
    for (char* row = strtok_s(layout.text, ";", &context);
         row && layout.count < _countof(layout.lines);
         row = strtok_s(nullptr, ";", &context))
    {
        while (*row == ' ' || *row == '\t')
            ++row;
        if (*row)
        {
            layout.lines[layout.count++] = row;
            const size_t length = strlen(row);
            if (length > widestRow)
                widestRow = length;
        }
    }

    layout.width = static_cast<int>(widestRow * 9) + 2 * kCompanionPadding;
    layout.height = static_cast<int>(layout.count) * kCompanionRowHeight +
        2 * kCompanionPadding;
}

void DrawCompanionPatch(DrawTooltipPatchFn drawPatch, size_t callRva,
                        ULONG_PTR caller, void* panel, TooltipRect nativeBounds,
                                      float p1, float p2, float p3,
                                      float p4, float p5, float p6)
{
    const auto base = reinterpret_cast<ULONG_PTR>(g_host->exeBase);
    CompanionLayout* layout = g_activeCompanion;
    if (layout && layout->count && !layout->drewBackground && panel &&
        caller == base + callRva + 6 &&
        nativeBounds.right > nativeBounds.left &&
        nativeBounds.bottom > nativeBounds.top)
    {
        constexpr LONG margin = 8;
        const LONG maxRight = GetSystemMetrics(SM_CXSCREEN) - margin;
        const LONG maxBottom = GetSystemMetrics(SM_CYSCREEN) - margin;
        const LONG maxLeft = maxRight - layout->width;
        const LONG maxTop = maxBottom - layout->height;
        if (maxLeft >= margin && maxTop >= margin)
        {
            const LONG alignedLeft = std::clamp(nativeBounds.left, margin, maxLeft);
            const LONG alignedTop = std::clamp(nativeBounds.top, margin, maxTop);
            const LONG left = nativeBounds.left - margin - layout->width;
            const LONG above = nativeBounds.top - margin - layout->height;
            const LONG right = nativeBounds.right + margin;
            const LONG below = nativeBounds.bottom + margin;
            LONG x = left;
            LONG y = alignedTop;
            if (left < margin)
            {
                if (above >= margin)
                {
                    x = alignedLeft;
                    y = above;
                    layout->side = "above";
                }
                else if (right <= maxLeft)
                {
                    x = right;
                    layout->side = "right";
                }
                else if (below <= maxTop)
                {
                    x = alignedLeft;
                    y = below;
                    layout->side = "below";
                }
            }
            if (x >= margin && x <= maxLeft && y >= margin && y <= maxTop)
            {
                layout->bounds = {x, y, x + layout->width, y + layout->height};
                // The game already prepared the texture and render state.
                drawPatch(panel, layout->bounds, p1, p2, p3, p4, p5, p6);
                layout->drewBackground = true;
            }
        }
    }
    drawPatch(panel, nativeBounds, p1, p2, p3, p4, p5, p6);
}

void __fastcall DrawTooltipPatchDetour(void* panel, TooltipRect bounds, float p1,
                                      float p2, float p3, float p4, float p5, float p6)
{
    DrawCompanionPatch(g_originalDrawTooltipPatch, kTooltipPatchCallRva,
                       reinterpret_cast<ULONG_PTR>(_ReturnAddress()), panel,
                       bounds, p1, p2, p3, p4, p5, p6);
}

void __fastcall DrawVehiclePatchDetour(void* panel, TooltipRect bounds, float p1,
                                      float p2, float p3, float p4, float p5, float p6)
{
    DrawCompanionPatch(g_originalDrawVehiclePatch, kVehiclePatchCallRva,
                       reinterpret_cast<ULONG_PTR>(_ReturnAddress()), panel,
                       bounds, p1, p2, p3, p4, p5, p6);
}

void DrawDefinitionRows(const CompanionLayout& layout, bool logPosition)
{
    if (!layout.count || !g_richPrintTraceCount)
        return;
    float minX = g_richPrintTraces[0].x;
    float topY = g_richPrintTraces[0].y;
    for (size_t i = 1; i < g_richPrintTraceCount; ++i)
    {
        const RichPrintTrace& trace = g_richPrintTraces[i];
        if (trace.x < minX)
            minX = trace.x;
        if (trace.y < topY)
            topY = trace.y;
    }

    const RichPrintTrace* style = nullptr;
    for (size_t i = 0; i < g_richPrintTraceCount; ++i)
    {
        const RichPrintTrace& trace = g_richPrintTraces[i];
        if (trace.y >= topY &&
            (!style || (trace.color == 0xFF990000 &&
                        style->color != 0xFF990000) ||
             (trace.color == style->color && trace.x < style->x)))
            style = &trace;
    }
    if (!style || !style->manager || !style->font)
        return;

    float x = static_cast<float>(layout.bounds.left + kCompanionPadding);
    float y = static_cast<float>(layout.bounds.top + kCompanionPadding);
    if (!layout.drewBackground)
    {
        x = minX - static_cast<float>(layout.width) - 24.0f;
        y = topY;
        if (x < 8.0f)
            x = 8.0f;
        const float maxY = static_cast<float>(
            GetSystemMetrics(SM_CYSCREEN) - layout.height - 8);
        if (y > maxY)
            y = maxY;
        if (y < 8.0f)
            y = 8.0f;
    }

    if (logPosition)
        Log("companion panel placement side=%s x=%.1f y=%.1f rows=%u estimate_width=%d background=%u",
            layout.side, x, y, layout.count, layout.width, layout.drewBackground ? 1u : 0u);

    for (unsigned i = 0; i < layout.count; ++i)
    {
        wchar_t wideRow[192] = {};
        const int converted = MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, layout.lines[i], -1, wideRow,
            static_cast<int>(_countof(wideRow)));
        if (converted > 0)
        {
            g_originalPrintLeftUnicode(
                style->manager, style->font, x,
                y + static_cast<float>(kCompanionRowHeight * i),
                style->color, L"%ls", wideRow);
        }
    }
}

struct VehicleSkill
{
    int type;
    float level;
    float crewLimit;
    float workerEffectiveness;
};
static_assert(sizeof(VehicleSkill) == 16);

struct VehicleRatings
{
    VehicleSkill rail = {};
    float gravelMining = 0;
    float groundworks = 0;
    float bulldozing = 0;
};

template<typename T>
bool ReadVehicleField(const void* vehicle, size_t offset, T& value)
{
    if (!vehicle)
        return false;
    const auto* field = static_cast<const unsigned char*>(vehicle) + offset;
    if (!g_host->readablePtr(field, sizeof(value)))
        return false;
    memcpy(&value, field, sizeof(value));
    return true;
}

const void* ResolveRailVehicle(const void* vehicle)
{
    constexpr size_t assembledVehicleOffset = 0x7C50;
    const void* assembled = nullptr;
    if (ReadVehicleField(vehicle, assembledVehicleOffset, assembled) && assembled)
        return assembled;
    return vehicle;
}

VehicleRatings ReadVehicleRatings(const void* vehicle)
{
    constexpr size_t skillsOffset = 0x8630;
    ULONG_PTR bounds[2] = {};
    if (!ReadVehicleField(vehicle, skillsOffset, bounds) ||
        !bounds[0] || bounds[1] <= bounds[0])
        return {};
    const size_t size = bounds[1] - bounds[0];
    if (size % sizeof(VehicleSkill) || size > 128 * sizeof(VehicleSkill) ||
        !g_host->readablePtr(reinterpret_cast<const void*>(bounds[0]), size))
        return {};

    constexpr int gravelMining = 0x03;
    constexpr int groundworks = 0x13;
    constexpr int bulldozing = 0x17;
    constexpr int railCrane = 0x16;
    constexpr int trackLayer = 0x1A;
    constexpr int railCraneWithEffectiveness = 0x1C;
    VehicleRatings ratings;
    for (size_t offset = 0; offset < size; offset += sizeof(VehicleSkill))
    {
        VehicleSkill skill = {};
        memcpy(&skill, reinterpret_cast<const void*>(bounds[0] + offset), sizeof(skill));
        if (!std::isfinite(skill.level) || skill.level <= 0)
            continue;
        switch (skill.type)
        {
        case gravelMining:
            if (!ratings.gravelMining)
                ratings.gravelMining = skill.level;
            break;
        case groundworks:
            if (!ratings.groundworks)
                ratings.groundworks = skill.level;
            break;
        case bulldozing:
            if (!ratings.bulldozing)
                ratings.bulldozing = skill.level;
            break;
        case railCrane:
        case trackLayer:
        case railCraneWithEffectiveness:
            if (!ratings.rail.level && std::isfinite(skill.crewLimit) &&
                skill.crewLimit > 0 && skill.crewLimit <= 10000 &&
                std::isfinite(skill.workerEffectiveness) && skill.workerEffectiveness > 0)
                ratings.rail = skill;
            break;
        }
    }
    return ratings;
}

void FormatVehicleRatings(const VehicleRatings& ratings, char* rows, size_t capacity)
{
    if (ratings.gravelMining)
        AppendRow(rows, capacity, "Gravel mining: %.6g; ", ratings.gravelMining);
    if (ratings.groundworks)
        AppendRow(rows, capacity, "Groundworks: %.6g; ", ratings.groundworks);
    if (ratings.bulldozing)
        AppendRow(rows, capacity, "Bulldozing: %.6g; ", ratings.bulldozing);
    if (ratings.rail.level)
    {
        // Scale the observed UK-25 run by the ratio of material capacities.
        constexpr double metresPerMaterialUnit = 465.0 / 175.0;
        AppendRow(rows, capacity,
                  u8"Max workers: %.0f; Work per worker: %.3g\u00D7; Distance per load: ~%.0f m",
                  ratings.rail.crewLimit, ratings.rail.workerEffectiveness,
                  ratings.rail.level * metresPerMaterialUnit);
    }
}

template<size_t N>
bool MatchesGameCode(size_t rva, const unsigned char (&bytes)[N])
{
    return rva <= g_host->exeSize && N <= g_host->exeSize - rva &&
        g_host->readablePtr(g_host->exeBase + rva, N) &&
        memcmp(g_host->exeBase + rva, bytes, N) == 0;
}

float __fastcall VehicleTooltipDetour(void* owner, float x, float y, const void* vehicle,
                                     int mode, bool option, bool railContext,
                                     TooltipRect* measuredBounds)
{
    const auto caller = reinterpret_cast<ULONG_PTR>(_ReturnAddress());
    const auto base = reinterpret_cast<ULONG_PTR>(g_host->exeBase);
    if (caller != base + kVehiclePurchaseDrawCallRva + 5 || mode != 3 ||
        measuredBounds)
        return g_originalVehicleTooltip(owner, x, y, vehicle, mode, option,
                                        railContext, measuredBounds);

    const VehicleRatings ratings = ReadVehicleRatings(ResolveRailVehicle(vehicle));
    char rows[256] = {};
    FormatVehicleRatings(ratings, rows, sizeof(rows));
    CompanionLayout layout;
    PrepareCompanionRows(layout, rows);
    if (!layout.count)
        return g_originalVehicleTooltip(owner, x, y, vehicle, mode, option,
                                        railContext, measuredBounds);

    CompanionLayout* previousCompanion = g_activeCompanion;
    g_activeCompanion = &layout;
    g_richPrintTraceCount = 0;
    g_captureRichPrints = true;
    const float height = g_originalVehicleTooltip(owner, x, y, vehicle, mode, option,
                                                  railContext, measuredBounds);
    g_captureRichPrints = false;
    g_activeCompanion = previousCompanion;

    const bool firstTrace = FirstRichTooltipTrace(kVehiclePurchaseDrawCallRva + 5,
                                                  const_cast<void*>(vehicle), 1);
    if (firstTrace && ratings.rail.level)
        Log("track builder purchase hover crew=%.0f effectiveness=%.3g materials_level=%.3g",
            ratings.rail.crewLimit, ratings.rail.workerEffectiveness, ratings.rail.level);
    if (firstTrace && (ratings.gravelMining || ratings.groundworks || ratings.bulldozing))
        Log("ground vehicle purchase hover rows=%s", rows);
    DrawDefinitionRows(layout, firstTrace);
    return height;
}

void StartVehicleTooltip()
{
    constexpr unsigned char prologue[] = {
        0x48, 0x8B, 0xC4, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41,
        0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xA8, 0xC8, 0xFC, 0xFF, 0xFF
    };
    constexpr unsigned char purchaseDraw[] = {
        0x4C, 0x8B, 0xCF, 0x49, 0x8B, 0xCE, 0xE8, 0xC4, 0x83, 0xFA, 0xFF
    };
    constexpr unsigned char patchCall[] = {0xFF, 0x15, 0xA2, 0xEC, 0x0A, 0x00};
    constexpr unsigned char skillBounds[] = {
        0x48, 0x8B, 0x86, 0x38, 0x86, 0x00, 0x00,
        0x48, 0x2B, 0x86, 0x30, 0x86, 0x00, 0x00, 0x48, 0xC1, 0xF8, 0x04
    };
    constexpr unsigned char trainboxBinding[] = {
        0x4E, 0x89, 0x94, 0x03, 0x50, 0x7C, 0x00, 0x00
    };
    constexpr char patchName[] =
        "?DrawFrom9Patch@C3D_PANEL2D@@QEAAXUC3DRECT@@MMMMMM@Z";
    constexpr size_t patchSlotRva = 0x8B18F8;

    if (!g_originalPrintLeftUnicode ||
        !MatchesGameCode(kVehicleTooltipRva, prologue) ||
        !MatchesGameCode(kVehiclePurchaseDrawCallRva - 6, purchaseDraw) ||
        !MatchesGameCode(kVehiclePatchCallRva, patchCall) ||
        !MatchesGameCode(0x801575, skillBounds) ||
        !MatchesGameCode(0x415287, trainboxBinding) ||
        g_host->exeSize < patchSlotRva + sizeof(void*) ||
        !g_host->findIatSlot ||
        g_host->findIatSlot(g_host->exeModule, "C3DDLL64.dll", patchName) !=
            reinterpret_cast<void**>(g_host->exeBase + patchSlotRva))
    {
        Log("vehicle purchase tooltip unavailable: native bindings did not validate");
        return;
    }

    if (!g_host->patchIat(
            g_host->exeModule, "C3DDLL64.dll", patchName,
            reinterpret_cast<void*>(&DrawVehiclePatchDetour),
            reinterpret_cast<void**>(&g_originalDrawVehiclePatch),
            "extended_tooltips vehicle background") ||
        !g_host->installInlineHook(
            g_host->exeBase + kVehicleTooltipRva,
            reinterpret_cast<void*>(&VehicleTooltipDetour),
            reinterpret_cast<void**>(&g_originalVehicleTooltip), prologue,
            sizeof(prologue), "extended_tooltips vehicle purchase tooltip"))
    {
        Log("vehicle purchase tooltip unavailable: native hook was refused");
        return;
    }

    Log("vehicle purchase tooltip active");
}

const wchar_t* __fastcall GetStringDetour(void* language, int stringId)
{
    const wchar_t* result = g_originalGetString
        ? g_originalGetString(language, stringId) : nullptr;
    const ULONG_PTR address = reinterpret_cast<ULONG_PTR>(_ReturnAddress());
    const ULONG_PTR base = reinterpret_cast<ULONG_PTR>(g_host->exeBase);
    if (result && address >= base && address - base < g_host->exeSize)
    {
        const ULONG_PTR callerRva = address - base;
        const ULONGLONG key =
            (static_cast<ULONGLONG>(callerRva) << 32) |
            static_cast<unsigned>(stringId);
        size_t slot = static_cast<size_t>(
            (callerRva ^ (static_cast<ULONG_PTR>(
                static_cast<unsigned>(stringId)) * 0x9E3779B1u)) &
            (kLanguageStringHashCapacity - 1));
        bool registered = false;

        for (size_t probe = 0; probe < kLanguageStringHashCapacity; ++probe)
        {
            const LONG64 stored = InterlockedCompareExchange64(
                &g_languageStringKeys[slot], static_cast<LONG64>(key), 0);
            if (stored == 0 || static_cast<ULONGLONG>(stored) == key)
            {
                if (stored == 0)
                {
                    if (callerRva == 0x00855B1A ||
                        callerRva == 0x00855DEA)
                    {
                        char text[128] = {};
                        FormatLanguageText(result, text, sizeof(text));
                        Log("vehicle-language caller_rva=0x%08X id=0x%X text=\"%s\"",
                            static_cast<unsigned>(callerRva),
                            static_cast<unsigned>(stringId), text);
                    }
                    else
                    {
                        Log("language-string caller_rva=0x%08X id=0x%X",
                            static_cast<unsigned>(callerRva),
                            static_cast<unsigned>(stringId));
                    }
                }
                registered = true;
                break;
            }
            slot = (slot + 1) & (kLanguageStringHashCapacity - 1);
        }
        if (!registered &&
            InterlockedCompareExchange(&g_languageStringOverflowLogged, 1, 0) == 0)
        {
            Log("language-string caller trace reached its %u unique-call limit",
                static_cast<unsigned>(kLanguageStringHashCapacity));
        }
    }
    return result;
}

void __fastcall RichTooltipDetour(void* owner, float x, float y,
                                  void* buildingTemplate, void* measuredSize,
                                  void* anchor, unsigned char draw)
{
    const void* returnAddress = _ReturnAddress();
    ULONG_PTR callerRva = 0;
    const ULONG_PTR address = reinterpret_cast<ULONG_PTR>(returnAddress);
    const ULONG_PTR base = reinterpret_cast<ULONG_PTR>(g_host->exeBase);
    if (address >= base && address - base < g_host->exeSize)
        callerRva = address - base;

    float measuredSizeBefore[2] = {};
    const bool hasMeasuredSize = measuredSize && g_host->readablePtr &&
        g_host->readablePtr(measuredSize, sizeof(measuredSizeBefore));
    if (hasMeasuredSize)
        memcpy(measuredSizeBefore, measuredSize, sizeof(measuredSizeBefore));

    const bool firstTrace =
        FirstRichTooltipTrace(callerRva, buildingTemplate, draw);
    const bool captureText =
        callerRva == kConstructionTooltipDrawCallerRva &&
        !measuredSize && draw != 0;
    char nameHints[240] = {};
    char definitionPath[256] = {};
    const char* rows = nullptr;
    if (firstTrace || captureText)
    {
        FindTemplateNameHints(buildingTemplate, nameHints,
                              sizeof(nameHints));
        FindDefinitionPath(buildingTemplate, definitionPath,
                           sizeof(definitionPath));
        rows = GetDefinitionRows(definitionPath);
    }
    if (firstTrace)
    {
        Log("rich-tooltip call caller_rva=0x%08X owner=%p template=%p draw=%u x=%.1f y=%.1f names=%s definition=%s rows=%s size=%p anchor=%p",
            static_cast<unsigned>(callerRva), owner, buildingTemplate,
            static_cast<unsigned>(draw), x, y, nameHints,
            definitionPath[0] ? definitionPath : "<not-found>",
            rows ? rows : "<not-cached>", measuredSize, anchor);
    }
    CompanionLayout layout;
    CompanionLayout* previousCompanion = g_activeCompanion;
    g_activeCompanion = nullptr;
    if (captureText)
    {
        PrepareCompanionRows(layout, rows);
        g_activeCompanion = &layout;
        g_richPrintTraceCount = 0;
        g_captureRichPrints = true;
    }

    if (g_originalRichTooltip)
        g_originalRichTooltip(owner, x, y, buildingTemplate, measuredSize,
                              anchor, draw);

    g_activeCompanion = previousCompanion;
    if (captureText)
        g_captureRichPrints = false;

    if (firstTrace)
    {
        Log("rich-tooltip native text calls=%u",
            static_cast<unsigned>(g_richPrintTraceCount));
        for (size_t i = 0; i < g_richPrintTraceCount; ++i)
        {
            const RichPrintTrace& trace = g_richPrintTraces[i];
            Log("rich-tooltip text font=%p x=%.1f y=%.1f color=0x%08X value=\"%s\"",
                trace.font, trace.x, trace.y, trace.color, trace.text);
        }
        if (measuredSize)
        {
            float measuredSizeAfter[2] = {};
            const bool hasSizeAfter = g_host->readablePtr &&
                g_host->readablePtr(measuredSize, sizeof(measuredSizeAfter));
            if (hasSizeAfter)
                memcpy(measuredSizeAfter, measuredSize, sizeof(measuredSizeAfter));
            Log("rich-tooltip measured-size readable=%u before=%.3f,%.3f after=%u:%.3f,%.3f",
                hasMeasuredSize ? 1u : 0u, measuredSizeBefore[0],
                measuredSizeBefore[1], hasSizeAfter ? 1u : 0u,
                measuredSizeAfter[0], measuredSizeAfter[1]);
        }
    }
    if (captureText)
        DrawDefinitionRows(layout, firstTrace);
}
}

extern "C" void ObservePrintLeftUnicode(void* manager, void* font,
                                         float x, float y,
                                         unsigned long color,
                                         const wchar_t* text)
{
    if (g_captureRichPrints && g_richPrintTraceCount < kRichPrintTraceCapacity)
    {
        RichPrintTrace& trace = g_richPrintTraces[g_richPrintTraceCount++];
        trace.manager = manager;
        trace.font = font;
        trace.x = x;
        trace.y = y;
        trace.color = color;
        FormatLanguageText(text, trace.text, sizeof(trace.text));
    }
}

extern "C" __declspec(dllexport) const char TsmPluginTargetVersion[] =
    "0.4.6";

extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion()
{
    return TSM_API_VERSION;
}

extern "C" __declspec(dllexport) int TsmPluginInit(
    const TsmHost* host, TsmPluginInfo* info)
{
    if (info)
    {
        info->name = kPluginName;
        info->version = kPluginVersion;
    }

    if (!host || host->apiVersion < 3 ||
        host->structSize < offsetof(TsmHost, vfsRoot) ||
        !host->exeBase || !host->exeSize || !host->log ||
        !host->readablePtr || !host->installInlineHook || !host->patchIat)
        return 1;

    g_host = host;
    Log("host ready; waiting for verified hover bindings");
    return 0;
}

extern "C" __declspec(dllexport) int TsmPluginStart()
{
    if (!g_host)
        return 1;

    static constexpr size_t kNativePrologueSize = 21;
    static constexpr size_t kHookJumpSize = 14;
    if (kRichTooltipRva > g_host->exeSize ||
        kNativePrologueSize > g_host->exeSize - kRichTooltipRva)
    {
        Log("rich-tooltip probe disabled: target is outside the executable");
        return 1;
    }

    unsigned char expected[kNativePrologueSize] = {};
    unsigned char* target = g_host->exeBase + kRichTooltipRva;
    if (!ReadExpectedRichTooltip(target, expected, sizeof(expected)))
    {
        Log("rich-tooltip probe disabled: target is neither the known native function nor the known Construction Market Estimate hook");
        return 1;
    }

    size_t stolen = memcmp(expected, "\xFF\x25\0\0\0\0", 6) == 0
        ? kHookJumpSize : kNativePrologueSize;
    if (!g_host->installInlineHook(
            target, reinterpret_cast<void*>(&RichTooltipDetour),
            reinterpret_cast<void**>(&g_originalRichTooltip), expected,
            stolen, "extended_tooltips rich building tooltip trace"))
    {
        Log("rich-tooltip probe disabled: hook refused");
        return 1;
    }

    Log("rich-tooltip trace active at rva 0x%X; existing plugin and vanilla calls preserved",
        static_cast<unsigned>(kRichTooltipRva));

    constexpr char patchName[] =
        "?DrawFromNew9Patch@C3D_PANEL2D@@QEAAXUC3DRECT@@MMMMMM@Z";
    constexpr unsigned char patchCall[] = {0xFF, 0x15, 0xF6, 0xDE, 0x0B, 0x00};
    constexpr size_t patchImportRva = 0x8B19A8;
    const bool knownPatchCall = g_host->exeSize >= patchImportRva + sizeof(void*) &&
        g_host->readablePtr(g_host->exeBase + kTooltipPatchCallRva, sizeof(patchCall)) &&
        memcmp(g_host->exeBase + kTooltipPatchCallRva, patchCall, sizeof(patchCall)) == 0 &&
        g_host->findIatSlot &&
        g_host->findIatSlot(g_host->exeModule, "C3DDLL64.dll", patchName) ==
            reinterpret_cast<void**>(g_host->exeBase + patchImportRva);
    if (knownPatchCall && g_host->patchIat(
            g_host->exeModule, "C3DDLL64.dll", patchName,
            reinterpret_cast<void*>(&DrawTooltipPatchDetour),
            reinterpret_cast<void**>(&g_originalDrawTooltipPatch),
            "extended_tooltips companion background"))
        Log("companion background hook active at the native tooltip draw");
    else
        Log("companion background unavailable: native draw binding did not validate or the hook was refused");
    if (g_host->patchIat(
            g_host->exeModule, "C3DDLL64.dll",
            "?GetString@C3D_LANGUAGE@@QEAAPEA_WH@Z",
            reinterpret_cast<void*>(&GetStringDetour),
            reinterpret_cast<void**>(&g_originalGetString),
            "extended_tooltips language string caller trace"))
    {
        Log("language-string caller trace active; logging each game caller and string ID once");
    }
    else
    {
        Log("language-string caller trace unavailable: C3D_LANGUAGE::GetString import hook was refused");
    }

    if (g_host->patchIat(
            g_host->exeModule, "C3DDLL64.dll",
            "?PrintLeftUnicode@C3D_FONTMANAGER@@QEAAXPEAVC3D_FONT@@MMKPEB_WZZ",
            reinterpret_cast<void*>(&PrintLeftUnicodeTraceThunk),
            reinterpret_cast<void**>(&g_originalPrintLeftUnicode),
            "extended_tooltips native building text trace"))
    {
        Log("native variadic font text trace active for building tooltip rendering");
    }
    else
    {
        Log("native font text trace unavailable: PrintLeftUnicode import hook was refused");
    }

    StartVehicleTooltip();
    return 0;
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(module);
    return TRUE;
}


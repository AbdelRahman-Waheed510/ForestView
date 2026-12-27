#pragma once

// ============================================================
// DEPENDENCIES
// ============================================================

#include <filesystem>
#include <string>
#include <vector>
#include <optional>
#include <cstdint>

#include "Utils/utils.h"

#include <glad/glad.h>
#include <imgui.h>

namespace fs = std::filesystem;

// ============================================================
// UI TYPES
// ============================================================

enum viewType
{
    LARGE_THUMBNAILS,
    ROWS,
};

enum openTapType
{
    NEW,
    COPY,
    NEW_WITH_PATH
};

enum class Theme
{
    DARK_MODE,
    DARK_MODE_V2,
    LIGHT_MODE,
    TEST,
};

struct Style
{
    ImVec2 windowPadding = ImVec2(10, 7);
    ImVec2 framePadding = ImVec2(8, 5);
    ImVec2 itemSpacing = ImVec2(6, 6);
    ImVec2 itemInnerSpacing = ImVec2(6, 4);
    ImVec2 cellPadding = ImVec2(8, 6);

    float indentSpacing = 18.0f;
    float scrollbarSize = 13.0f;
    float grabMinSize = 10.0f;

    float windowRounding = 0.0f;
    float frameRounding = 5.0f;
    float scrollbarRounding = 5.0f;
    float grabRounding = 5.0f;
    float tabRounding = 4.0f;
    float popupRounding = 4.0f;
    float childRounding = 3.0f;

    ImVec4 unique_color = ImVec4(0.38f, 0.60f, 0.95f, 1.0f);
    ImVec4 unique_color_2 = ImVec4(1.000f, 0.624f, 0.000f, 1.000f);

    void ResetColors()
    {
        unique_color = ImVec4(0.38f, 0.60f, 0.95f, 1.0f);
        unique_color_2 = ImVec4(1.000f, 0.624f, 0.000f, 1.000f);
    }

    void Reset()
    {
        windowPadding = ImVec2(10, 7);
        framePadding = ImVec2(8, 5);
        itemSpacing = ImVec2(6, 6);
        itemInnerSpacing = ImVec2(6, 4);
        cellPadding = ImVec2(8, 6);

        indentSpacing = 18.0f;
        scrollbarSize = 13.0f;
        grabMinSize = 10.0f;

        windowRounding = 0.0f;
        frameRounding = 5.0f;
        scrollbarRounding = 5.0f;
        grabRounding = 5.0f;
        tabRounding = 4.0f;
        popupRounding = 4.0f;
        childRounding = 3.0f;
    }
};


// ============================================================
// INPUT TYPES
// ============================================================

struct KeyPressedData
{
    ImGuiKey key;
    wchar_t englishUpper;
    wchar_t englishLower;
    wchar_t arabicChar;
};

static constexpr KeyPressedData s_alphabetMappings[] = {
    { ImGuiKey_A, L'A', L'a', L'\u0634' }, // SHEEN
    { ImGuiKey_B, L'B', L'b', L'\u0644' }, // LAM
    { ImGuiKey_C, L'C', L'c', L'\u0624' }, // WAW WITH HAMZA ABOVE
    { ImGuiKey_D, L'D', L'd', L'\u064A' }, // YEH
    { ImGuiKey_E, L'E', L'e', L'\u062B' }, // THEH
    { ImGuiKey_F, L'F', L'f', L'\u0628' }, // BEH
    { ImGuiKey_G, L'G', L'g', L'\u0644' }, // LAM
    { ImGuiKey_H, L'H', L'h', L'\u0627' }, // ALEF
    { ImGuiKey_I, L'I', L'i', L'\u0647' }, // HEH
    { ImGuiKey_J, L'J', L'j', L'\u062A' }, // TEH
    { ImGuiKey_K, L'K', L'k', L'\u0646' }, // NOON
    { ImGuiKey_L, L'L', L'l', L'\u0645' }, // MEEM
    { ImGuiKey_M, L'M', L'm', L'\u0629' }, // TEH MARBUTA
    { ImGuiKey_N, L'N', L'n', L'\u0649' }, // ALEF MAKSURA
    { ImGuiKey_O, L'O', L'o', L'\u062E' }, // KHAH
    { ImGuiKey_P, L'P', L'p', L'\u062D' }, // HAH
    { ImGuiKey_Q, L'Q', L'q', L'\u0636' }, // DAD
    { ImGuiKey_R, L'R', L'r', L'\u0642' }, // QAF
    { ImGuiKey_S, L'S', L's', L'\u0633' }, // SEEN
    { ImGuiKey_T, L'T', L't', L'\u0641' }, // FEH
    { ImGuiKey_U, L'U', L'u', L'\u0639' }, // AIN
    { ImGuiKey_V, L'V', L'v', L'\u0631' }, // REH
    { ImGuiKey_W, L'W', L'w', L'\u0635' }, // SAD
    { ImGuiKey_X, L'X', L'x', L'\u0621' }, // HAMZA
    { ImGuiKey_Y, L'Y', L'y', L'\u063A' }, // GHAIN
    { ImGuiKey_Z, L'Z', L'z', L'\u0626' }, // YEH WITH HAMZA ABOVE
};


// ============================================================
// FILE TYPES
// ============================================================

enum class NewType
{
    FOLDER,
    REG_FILE,
    TEXT_DOCUMENT,           // .txt
    POWER_POINT,              // .pptx
    WORD,                     // .docx
    RAR,                      // .rar
    ZIP,                      // .zip
    EXCEL,                    // .xlsx
    BITMAP,                   // .bmp
    PUBLISHER_DOCUMENT,       // .pub
    ACCESS_DATABASE          // .accdb
};

enum class AccessResult
{
    OK,
    NOT_FOUND,
    ACCESS_DENIED,
    LOCKED_OR_IN_USE, // This is only for files
    NOT_A_DIRECTORY,
    NOT_READY,
    SYMLINK_LOOP,
    OTHER
};

struct fileSize
{
    double size;
    std::string label;
};

struct ExtentionSelected
{
    std::string ext;
    bool selected = false;
};


// ============================================================
// FILE OPERATION RESULTS
// ============================================================

struct RenameReturn
{
    std::optional<fs::path> finalPath;
    bool success;
    std::optional<std::string> msg;
};

struct CopyReturn
{
    std::optional<fs::path> finalPath;
    std::optional<std::string> msg;
};

struct EntryDataReturn
{
    double directorySize = 0.0;
    int filesCount = 0;
};


// ============================================================
// FILE ANALYSIS RESULTS
// ============================================================

struct Duplicate
{
    fs::path path;
    std::uintmax_t size;
    std::string name;
    int groupId = 0;

    Duplicate(const fs::path& path, const std::uintmax_t sze, const int gid)
    {
        update_path(path);
        size = sze;
        groupId = gid;
    }

    void update_path(const fs::path& pa)
    {
        path = pa;
        name = Utils::to_display_sring(Utils::path_to_utf8(pa));
    }

    bool operator==(const Duplicate& other) const = default;

    bool operator==(const fs::path& otherPath) const
    {
        return path == otherPath;
    }
};

struct EmptyFolder
{
    fs::path path;
    std::string name;

    EmptyFolder(const fs::path& path)
    {
        update_path(path);
    }

    void update_path(const fs::path& pa)
    {
        path = pa;
        name = Utils::to_display_sring(Utils::path_to_utf8(pa));
    }

    bool operator==(const EmptyFolder& other) const = default;

    bool operator==(const fs::path& otherPath) const
    {
        return path == otherPath;
    }
};

struct LargestFile
{
    fs::path path;
    std::uintmax_t size;
    std::string name;

    LargestFile(const fs::path& path, const std::uintmax_t sze)
    {
        update_path(path);
        size = sze;
    }

    void update_path(const fs::path& pa)
    {
        path = pa;
        name = Utils::to_display_sring(Utils::path_to_utf8(pa));
    }

    bool operator==(const LargestFile& other) const = default;

    bool operator==(const fs::path& otherPath) const
    {
        return path == otherPath;
    }
};


// ============================================================
// EXPLORER TYPES
// ============================================================

struct Entry
{
    fs::directory_entry entry;
    GLuint textureId;
    std::string name;
    uint32_t id;
};

enum class SortType
{
    NAME,
    SIZE,
    LAST_MODIFIED,
};

enum class SortOrder
{
    ASCENDING,
    DESCENDING
};

enum class FilterOptions
{
    NONE,
    FILES,
    FOLDERS,
    ALL
};

enum class SearchBy
{
    NAME,
    EXTENTION,
};

enum class SearchFor
{
    FILE,
    FOLDER,
};

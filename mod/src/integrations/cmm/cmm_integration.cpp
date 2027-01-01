// Crimson Mod Menu integration layer: runtime detection of CrimsonModMenu.asi determines whether this mod is registered.
// When the host is not detected, Initialize performs no action.

#include "integrations/cmm/cmm_integration.h"

#include <Windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <string.h>

#include "core/log.h"
#include "core/paths.h"
#include "version.h"

// Both the C API header and the C++ SDK header are included; the API table is negotiated through the SDK's crimson::v1::LoadApi function.
#include <crimson_mod_menu_api.h>
#include <crimson_mod_menu.hpp>

namespace bm::cmm
{
    namespace
    {
        // Setting definitions matching the [settings] section of SpeederBike.ini one to one.
        struct SettingDef
        {
            // CMM item key, also the INI key name.
            const char* key;
            // Wide form of the INI key name.
            const wchar_t* wkey;
            // Default, same as the mod's compiled-in defaults.
            int def;
            // Minimum legal value.
            int lo;
            // Maximum legal value.
            int hi;
            // Slider step.
            int step;
            // Whether it is a boolean toggle.
            bool isBool;
        };

        enum { kGive, kGround, kSlowest, kVolume, kCount };

        const SettingDef kSettings[kCount] = {
            {"GiveSpeeder",  L"GiveSpeeder",  1,   0,    1,    0,  true },
            {"GroundSpeed",  L"GroundSpeed",  350, 10,   1000, 10, false},
            {"SlowestPush",  L"SlowestPush",  15,  5,    100,  1,  false},
            {"EngineVolume", L"EngineVolume", 60,  0,    100,  1,  false},
        };

        const char kModId[] = "SpeederBike";
        // The tab key and section key both take the INI section name for easy cross-reference.
        const char kTabKey[] = "settings";
        const char kSectionKey[] = "settings";

        // The working values shown in the menu and the snapshot of the last successful save, both static for the process lifetime.
        std::atomic<int> g_work[kCount];
        std::atomic<int> g_saved[kCount];

        // The negotiated host function table and the save event; the host stays loaded and this module never unloads it.
        crimson::v1::ModHostSession g_session;
        HANDLE g_saveEvent = nullptr;

        struct Labels
        {
            // Language code.
            const char* code;
            const char* modName;
            const char* modDescription;
            const char* tabTitle;
            const char* sectionTitle;
            const char* itemTitle[kCount];
            const char* itemDesc[kCount];
        };

        // English-only UI strings matching the mod's original language.
        const Labels kLabels[] = {
            {
                "eng",
                "Speeder Bike",
                "A speeder bike that rides on the ground, beside Broomy when that is installed too.",
                "Settings",
                "Speeder Bike",
                {
                    "Give the speeder",
                    "Speed (percent of the Wyvern ground speed)",
                    "Speed at the lightest stick push (percent)",
                    "Engine volume (percent)",
                },
                {
                    "Give the speeder to a save that does not have it yet. Read at startup, so changes apply after a game restart.",
                    "Percent of the Wyvern ground speed; the default 350 runs at roughly 140 kilometers per hour. Read at startup, so changes apply after a game restart.",
                    "On a controller the speed follows how far the left stick is pushed; 100 keeps one speed. Read at startup, so changes apply after a game restart.",
                    "Engine sound while riding; 0 turns it off. Read at startup, so changes apply after a game restart.",
                },
            },
        };

        constexpr size_t kLabelCount = sizeof(kLabels) / sizeof(kLabels[0]);

        size_t LangIndex(const char* lang) noexcept
        {
            if (lang)
                for (size_t i = 0; i < kLabelCount; ++i)
                    if (strcmp(lang, kLabels[i].code) == 0) return i;
            // English fallback.
            return 0;
        }

        // One static page per language; current_value is refreshed from the working values on every query.
        struct Page
        {
            CrimsonModTabDescriptor tab;
            CrimsonModSettingItem items[kCount];
            CrimsonModSection section;
        };

        Page g_pages[kLabelCount];
        // Serializes page refreshes; the host deep-copies before the callback returns, so holding the lock until return is enough.
        std::mutex g_pageMutex;

        int ClampInt(int v, int lo, int hi) noexcept { return v < lo ? lo : v > hi ? hi : v; }

        CrimsonModSettingItem MakeItem(const SettingDef& def, const char* title, const char* desc) noexcept
        {
            CrimsonModSettingItem item{};
            item.key = def.key;
            item.title = title;
            item.description = desc;
            item.control_type = def.isBool ? CRIMSON_CONTROL_TOGGLE : CRIMSON_CONTROL_SLIDER;
            // Build the default and current values with the SDK's crimson::Value helpers.
            item.default_value = def.isBool ? crimson::Value(def.def != 0) : crimson::Value(def.def);
            item.current_value = item.default_value;
            if (!def.isBool)
            {
                item.constraints.min_value = static_cast<float>(def.lo);
                item.constraints.max_value = static_cast<float>(def.hi);
                item.constraints.step = static_cast<float>(def.step);
                item.constraints.is_integer = 1;
                item.constraints.value_format = "%d%%";
            }
            // Every setting is read at startup, so the host asks for a game restart after saving.
            item.requires_restart = 1;
            return item;
        }

        void BuildPages() noexcept
        {
            for (size_t li = 0; li < kLabelCount; ++li)
            {
                const Labels& L = kLabels[li];
                Page& p = g_pages[li];
                p = Page{};
                p.tab.key = kTabKey;
                p.tab.title = L.tabTitle;
                for (int i = 0; i < kCount; ++i)
                    p.items[i] = MakeItem(kSettings[i], L.itemTitle[i], L.itemDesc[i]);
                p.section.key = kSectionKey;
                p.section.title = L.sectionTitle;
                p.section.items = p.items;
                p.section.item_count = kCount;
                p.section.collapsible = 0;
                p.section.default_collapsed = 0;
            }
        }

        int GetModInfo(const char* lang, CrimsonModInfo* out, void*) noexcept
        {
            try
            {
                if (!out) return 0;
                const Labels& L = kLabels[LangIndex(lang)];
                out->mod_name = L.modName;
                out->mod_description = L.modDescription;
                return 1;
            }
            catch (...) { return 0; }
        }

        int GetTabs(const char* lang, CrimsonModTabList* out, void*) noexcept
        {
            try
            {
                if (!out) return 0;
                out->tabs = &g_pages[LangIndex(lang)].tab;
                out->tab_count = 1;
                return 1;
            }
            catch (...) { return 0; }
        }

        int GetTabContent(const char* tabKey, const char* lang, CrimsonModTabContent* out, void*) noexcept
        {
            try
            {
                if (!out || !tabKey || strcmp(tabKey, kTabKey) != 0) return 0;
                std::lock_guard<std::mutex> lock(g_pageMutex);
                Page& p = g_pages[LangIndex(lang)];
                for (int i = 0; i < kCount; ++i)
                {
                    // Refresh the current value from the working values with the crimson::Value helpers.
                    p.items[i].current_value = kSettings[i].isBool
                        ? crimson::Value(g_work[i].load() != 0)
                        : crimson::Value(g_work[i].load());
                }
                out->sections = &p.section;
                out->section_count = 1;
                return 1;
            }
            catch (...) { return 0; }
        }

        // Merges one setting change into the working values; wrong types are ignored and numbers are clamped into range.
        void ApplyValue(const char* tabKey, const char* itemKey, const CrimsonSettingValue& value) noexcept
        {
            if (!tabKey || !itemKey || strcmp(tabKey, kTabKey) != 0) return;
            for (int i = 0; i < kCount; ++i)
            {
                if (strcmp(itemKey, kSettings[i].key) != 0) continue;
                if (kSettings[i].isBool)
                {
                    if (value.type != CRIMSON_VALUE_BOOL) return;
                    g_work[i].store(value.bool_val ? 1 : 0);
                }
                else
                {
                    if (value.type != CRIMSON_VALUE_INT) return;
                    g_work[i].store(ClampInt(value.int_val, kSettings[i].lo, kSettings[i].hi));
                }
                return;
            }
        }

        void OnSettingChanged(const char* tabKey, const char* itemKey, const CrimsonSettingValue* value, void*) noexcept
        {
            try { if (value) ApplyValue(tabKey, itemKey, *value); }
            catch (...) {}
        }

        void ResetDefaults(const char* tabKey, void*) noexcept
        {
            try
            {
                // A null tabKey means every tab and is handled the same way.
                if (tabKey && strcmp(tabKey, kTabKey) != 0) return;
                for (int i = 0; i < kCount; ++i) g_work[i].store(kSettings[i].def);
            }
            catch (...) {}
        }

        void OnSaveConfig(const CrimsonModConfigEntry* entries, uint32_t count, void*) noexcept
        {
            try
            {
                // Borrowed strings and values are merged into owned state immediately; the disk write goes to the worker thread, keeping file I/O out of host callbacks.
                for (uint32_t e = 0; entries && e < count; ++e)
                    ApplyValue(entries[e].tab_key, entries[e].item_key, entries[e].value);
                if (g_saveEvent) SetEvent(g_saveEvent);
            }
            catch (...) {}
        }

        int OnDiscard(const char* const*, uint32_t, void*) noexcept
        {
            try
            {
                // On discard, restore the working values from the last successful save snapshot, with no file I/O inside the callback.
                for (int i = 0; i < kCount; ++i) g_work[i].store(g_saved[i].load());
                return 1;
            }
            catch (...) { return 0; }
        }

        // Same contract as ReadSetting in mod.cpp: read the mod owned INI, falling back to the compiled-in defaults.
        int ReadIniInt(const SettingDef& def)
        {
            const std::wstring path = bm::Paths::File(BM_INI);
            const int v = static_cast<int>(GetPrivateProfileIntW(L"settings", def.wkey, def.def, path.c_str()));
            return ClampInt(v, def.lo, def.hi);
        }

        std::string Trim(const std::string& s)
        {
            const size_t b = s.find_first_not_of(" \t");
            if (b == std::string::npos) return "";
            const size_t e = s.find_last_not_of(" \t");
            return s.substr(b, e - b + 1);
        }

        bool IsSectionHeader(const std::string& line, const char* name)
        {
            const std::string t = Trim(line);
            if (t.size() < 2 || t.front() != '[' || t.back() != ']') return false;
            return _stricmp(t.substr(1, t.size() - 2).c_str(), name) == 0;
        }

        bool IsAnySectionHeader(const std::string& line)
        {
            const std::string t = Trim(line);
            return t.size() >= 2 && t.front() == '[' && t.back() == ']';
        }

        // Replaces only the value of the named key; the rest of the file (comments, order, encoding, line endings, ;@ metadata lines) is preserved verbatim.
        // Returns whether the text changed.
        bool ReplaceIniInt(std::string& text, const char* key, int value)
        {
            // CRLF by default; LF only when the file is clearly LF-only.
            const std::string eol =
                (text.find("\r\n") == std::string::npos && text.find('\n') != std::string::npos) ? "\n" : "\r\n";
            const std::string number = std::to_string(value);

            std::string out;
            out.reserve(text.size() + 64);
            bool inSection = false;
            bool done = false;
            bool changed = false;

            size_t pos = 0;
            while (pos < text.size())
            {
                const size_t nl = text.find('\n', pos);
                std::string line = nl == std::string::npos ? text.substr(pos) : text.substr(pos, nl - pos);
                std::string ending;
                if (nl != std::string::npos)
                {
                    ending = "\n";
                    if (!line.empty() && line.back() == '\r')
                    {
                        line.pop_back();
                        ending = "\r\n";
                    }
                }
                pos = nl == std::string::npos ? text.size() : nl + 1;

                if (IsAnySectionHeader(line))
                {
                    if (inSection && !done)
                    {
                        // The section ends before the key appeared: add the key before the next section header.
                        out += key; out += '='; out += number; out += eol;
                        done = true;
                        changed = true;
                    }
                    inSection = IsSectionHeader(line, "settings");
                    out += line;
                    out += ending;
                    continue;
                }

                if (inSection && !done)
                {
                    const size_t eq = line.find('=');
                    if (eq != std::string::npos && _stricmp(Trim(line.substr(0, eq)).c_str(), key) == 0)
                    {
                        // Keep everything before the '=' and any trailing comment; only the value itself is replaced.
                        std::string tail;
                        const size_t semi = line.find(';', eq + 1);
                        if (semi != std::string::npos)
                        {
                            size_t keep = semi;
                            while (keep > eq + 1 && (line[keep - 1] == ' ' || line[keep - 1] == '\t')) --keep;
                            tail = line.substr(keep);
                        }
                        const std::string replaced = line.substr(0, eq + 1) + number + tail;
                        if (replaced != line) changed = true;
                        out += replaced;
                        out += ending;
                        done = true;
                        continue;
                    }
                }

                out += line;
                out += ending;
            }

            if (!done)
            {
                if (!out.empty() && out.back() != '\n') out += eol;
                if (!inSection)
                {
                    // Not even a [settings] section exists (for example the file is missing): create the header too.
                    out += "[settings]";
                    out += eol;
                }
                out += key; out += '='; out += number; out += eol;
                changed = true;
            }

            if (changed) text.swap(out);
            return changed;
        }

        // Writes every working value back to the mod owned SpeederBike.ini and advances the saved snapshot on success.
        void SaveToIni()
        {
            const std::wstring path = bm::Paths::File(BM_INI);

            std::string text;
            if (FILE* f = _wfopen(path.c_str(), L"rb"))
            {
                char buf[4096];
                size_t n = 0;
                while ((n = fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, n);
                fclose(f);
            }

            std::string updated = text;
            for (int i = 0; i < kCount; ++i)
                ReplaceIniInt(updated, kSettings[i].key, g_work[i].load());

            if (updated != text)
            {
                FILE* f = nullptr;
                if (_wfopen_s(&f, path.c_str(), L"wb") != 0 || !f)
                {
                    LOG_ERR("[cmm] %ls could not be written; the menu values stay unsaved.", path.c_str());
                    return;
                }
                const bool ok = fwrite(updated.data(), 1, updated.size(), f) == updated.size();
                fclose(f);
                if (!ok)
                {
                    LOG_ERR("[cmm] %ls was only partially written.", path.c_str());
                    return;
                }
                LOG("[cmm] settings saved to %ls; they apply after a game restart.", path.c_str());
            }

            // Whether or not the file changed, the snapshot advances to the values just written.
            for (int i = 0; i < kCount; ++i) g_saved[i].store(g_work[i].load());
        }

        DWORD WINAPI SaveWorker(LPVOID)
        {
            for (;;)
            {
                WaitForSingleObject(g_saveEvent, INFINITE);
                SaveToIni();
            }
            return 0;
        }
    }

    void Initialize()
    {
        try
        {
            if (!GetModuleHandleW(L"CrimsonModMenu.asi"))
            {
                LOG("[cmm] CrimsonModMenu.asi is not installed, running standalone.");
                return;
            }

            for (int i = 0; i < kCount; ++i)
            {
                g_work[i].store(ReadIniInt(kSettings[i]));
                g_saved[i].store(g_work[i].load());
            }

            BuildPages();

            CrimsonModRegistration reg{};
            reg.abi_version = CRIMSON_MOD_SETTINGS_ABI_VERSION;
            reg.struct_size = sizeof(reg);
            reg.mod_id = kModId;
            reg.fallback_name = BM_NAME;
            reg.mod_version = BM_VERSION;
            reg.mod_author = "Seth";
            reg.get_mod_info = &GetModInfo;
            reg.get_tabs = &GetTabs;
            reg.get_tab_content = &GetTabContent;
            reg.on_setting_changed = &OnSettingChanged;
            reg.reset_defaults = &ResetDefaults;
            reg.on_save_config = &OnSaveConfig;
            if (!g_session.Register(reg))
            {
                LOG_ERR("[cmm] Crimson Mod Menu registration failed, running standalone.");
                return;
            }

            if (CRIMSON_API_HAS(g_session.Api(), set_discard_callback))
                g_session.Api().set_discard_callback(kModId, &OnDiscard, nullptr);

            g_saveEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (g_saveEvent)
            {
                if (HANDLE h = CreateThread(nullptr, 0, &SaveWorker, nullptr, 0, nullptr)) CloseHandle(h);
                else LOG_ERR("[cmm] the save worker thread could not be created.");
            }

            LOG_OK("[cmm] registered as %s %s by Seth with Crimson Mod Menu.", BM_NAME, BM_VERSION);
        }
        catch (...)
        {
            LOG_ERR("[cmm] initialization failed, running standalone.");
        }
    }

    void Shutdown(bool processExiting)
    {
        g_session.Unregister(processExiting);
    }
}

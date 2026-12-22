// Bigger Quest Journal 1
//
// Skyrim keeps at most iMaxQuestObjectives entries in the player's journal list (3000 in the game). When a new objective is
// set and the list is longer than that, the game removes the oldest quest's entries from the front of the list, and those
// quests leave the Journal (checked in SkyrimSE.exe 1.6.1170: PlayerCharacter function 40510 at RVA 0x737cd0 finds or
// adds the entry, then compares the list's count with the setting's value at RVA 0x20140f8 and drops the front quest's run
// of entries). Loading a save has no such limit.
//
// The setting is created by the game itself (static setting object, Address Library id 381548, value 3000) and put in the
// INI setting collection, but its name "iMaxQuestObjectives" has no ":Section" part like every setting around it, so no
// line in Skyrim.ini can change it. This plugin finds it by name in the INI setting collection (works on SE and AE without
// addresses) and sets the value.
//
// Settings: Data\SKSE\Plugins\BiggerQuestJournal.ini iMaxQuestObjectives=20000 (default), and the F1 menu (SKSE Menu
// Framework) section "Bigger Quest Journal" slider; the F1 choice is saved in
// Documents\My Games\Skyrim Special Edition\SKSE\BiggerQuestJournal\BiggerQuestJournal.ini and wins over the default.
// Log: Documents\My Games\Skyrim Special Edition\SKSE\BiggerQuestJournal.log

#include <Windows.h>

#include <filesystem>

#include "SKSEMenuFramework.h"

SKSEPluginInfo(
	.Version = REL::Version{ 1, 0, 0, 0 },
	.Name = "BiggerQuestJournal"sv,
	.Author = "tonycubed2"sv,
	.StructCompatibility = SKSE::StructCompatibility::Independent,
	.RuntimeCompatibility = SKSE::VersionIndependence::AddressLibrary)

namespace
{
	constexpr int kGameDefault = 3000;
	constexpr int kMin = 3000;      // never below the game's own value
	constexpr int kMax = 1000000;

	std::atomic<int> g_limit{ 20000 };

	// ---------------------------------------------------------------- settings
	std::filesystem::path DefaultsPath()
	{
		wchar_t exe[MAX_PATH]{};
		GetModuleFileNameW(nullptr, exe, MAX_PATH);
		return std::filesystem::path(exe).parent_path() / L"Data" / L"SKSE" / L"Plugins" / L"BiggerQuestJournal.ini";
	}

	std::filesystem::path UserSettingsPath()
	{
		auto dir = SKSE::log::log_directory();
		if (!dir) {
			return {};
		}
		*dir /= L"BiggerQuestJournal";
		std::error_code ec;
		std::filesystem::create_directories(*dir, ec);
		return *dir / L"BiggerQuestJournal.ini";
	}

	void LoadSettings()
	{
		int value = 20000;
		for (const auto& file : { DefaultsPath(), UserSettingsPath() }) {
			if (!file.empty()) {
				value = static_cast<int>(GetPrivateProfileIntW(L"General", L"iMaxQuestObjectives", value, file.c_str()));
			}
		}
		g_limit = std::clamp(value, kMin, kMax);
	}

	void SaveLimit()
	{
		const auto file = UserSettingsPath();
		if (file.empty() || !WritePrivateProfileStringW(L"General", L"iMaxQuestObjectives", std::to_wstring(g_limit.load()).c_str(), file.c_str())) {
			logger::warn("F1 choice not saved (Windows error {})", GetLastError());
		}
	}

	// ---------------------------------------------------------------- the game's setting
	RE::Setting* FindSetting()
	{
		auto* inis = RE::INISettingCollection::GetSingleton();
		return inis ? inis->GetSetting("iMaxQuestObjectives") : nullptr;
	}

	// the list the Journal reads (PlayerCharacter objectives), for the log and the F1 menu
	std::size_t JournalEntries()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		return player ? player->GetPlayerRuntimeData().objectives.size() : 0;
	}

	void Apply(const char* a_when)
	{
		auto* s = FindSetting();
		if (!s) {
			logger::error("{}: the game's setting iMaxQuestObjectives was not found; the journal keeps the game's limit", a_when);
			return;
		}
		const int before = s->data.i;
		s->data.i = g_limit.load();
		logger::info("{}: iMaxQuestObjectives {} -> {}", a_when, before, s->data.i);
	}

	// ---------------------------------------------------------------- F1 menu
	void __stdcall RenderMenu()
	{
		int v = g_limit;
		ImGuiMCP::TextUnformatted("How many objectives the quest journal keeps before it removes the oldest quests.");
		ImGuiMCP::TextUnformatted(std::format("The game's own limit is {}.", kGameDefault).c_str());
		if (ImGuiMCP::SliderInt("Journal size", &v, kMin, 100000, "%d entries")) {
			g_limit = std::clamp(v, kMin, kMax);
			SaveLimit();
			Apply("F1");
		}
		const auto* s = FindSetting();
		ImGuiMCP::TextUnformatted(std::format("Now in the game: {} of {} entries used", JournalEntries(), s ? s->data.i : 0).c_str());
		ImGuiMCP::TextUnformatted("Quests that already left the journal: ReSaver Plus > Save check > \"Put back ... lost journal entries\".");
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			Apply("data loaded");
			if (SKSEMenuFramework::IsInstalled()) {
				SKSEMenuFramework::SetSection("Bigger Quest Journal");
				SKSEMenuFramework::AddSectionItem("Settings", RenderMenu);
				logger::info("F1 menu section added");
			} else {
				logger::warn("SKSE Menu Framework not found; no F1 menu (the INI still works)");
			}
			break;
		case SKSE::MessagingInterface::kPostLoadGame:
			Apply("save loaded");  // (in case anything set it back)
			logger::info("journal list: {} entries", JournalEntries());
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	if (auto log = spdlog::default_logger()) {
		log->flush_on(spdlog::level::trace);
	}
	logger::info("BiggerQuestJournal 1 loading; game runtime {}", REL::Module::get().version().string());
	LoadSettings();
	Apply("plugin load");
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}

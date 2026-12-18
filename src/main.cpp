#include "Config.h"
#include "MenuUI.h"
#include "RuneManager.h"

namespace
{
	void InitializeLogging()
	{
		auto path = SKSE::log::log_directory();
		if (!path) {
			return;
		}
		*path /= "ArcaneRunes.log";

		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
		auto log = std::make_shared<spdlog::logger>("global log", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::warn);
		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");

		spdlog::info("ArcaneRunes v1.0.0 initializing (Skyrim runtime: {})",
			REL::Module::get().version().string());
	}

	struct PlayerUpdateHook
	{
		static void Thunk(RE::PlayerCharacter* a_this, float a_delta)
		{
			func(a_this, a_delta);
			ArcaneRunes::RuneManager::GetSingleton().Update(a_delta);
		}

		static inline REL::Relocation<decltype(Thunk)> func;
	};

	void InstallHooks()
	{
		REL::Relocation<std::uintptr_t> playerVTable{ RE::VTABLE_PlayerCharacter[0] };
		PlayerUpdateHook::func = playerVTable.write_vfunc(0xAD, PlayerUpdateHook::Thunk);
		spdlog::info("Installed PlayerCharacter::Update hook (vtable 0xAD).");
	}

	void OnSKSEMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (!a_msg) {
			return;
		}
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kDataLoaded:
			ArcaneRunes::Config::GetSingleton().Load();
			InstallHooks();
			ArcaneRunes::MenuUI::Register();
			spdlog::info("kDataLoaded complete; ArcaneRunes is active.");
			break;
		case SKSE::MessagingInterface::kPreLoadGame:
		case SKSE::MessagingInterface::kNewGame:
			ArcaneRunes::RuneManager::GetSingleton().ResetAll();
			break;
		default:
			break;
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, false);
	InitializeLogging();

	if (auto* messaging = SKSE::GetMessagingInterface()) {
		messaging->RegisterListener(OnSKSEMessage);
	} else {
		spdlog::error("Failed to obtain SKSE MessagingInterface.");
		return false;
	}

	return true;
}

#include "Config.h"

#include <algorithm>
#include <cctype>

namespace ArcaneRunes
{
	namespace
	{
		constexpr std::array<const char*, static_cast<std::size_t>(RuneSchool::kCount)> kSchoolIds = {
			"fire", "frost", "shock", "restoration",
			"sun", "conjuration", "necromancy", "alteration",
			"illusion", "poison", "ward", "ritual"
		};

		constexpr std::array<const char*, static_cast<std::size_t>(RuneSchool::kCount)> kSchoolLabels = {
			"Fire", "Frost", "Shock", "Restoration",
			"Sun / Dawn", "Conjuration", "Necromancy", "Alteration",
			"Illusion", "Poison / Ash", "Ward / Shield", "Ritual / Master"
		};

		std::filesystem::path GetConfigPath()
		{
			return std::filesystem::path("Data") / "SKSE" / "Plugins" / "ArcaneRunes.json";
		}

		std::filesystem::path GetPresetsDir()
		{
			return std::filesystem::path("Data") / "SKSE" / "Plugins" / "ArcaneRunes_Presets";
		}

		std::string SanitizePresetName(std::string a_name)
		{
			std::string out;
			out.reserve(a_name.size());
			for (char c : a_name) {
				if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == ' ') {
					out.push_back(c);
				}
			}
			while (!out.empty() && out.front() == ' ') out.erase(out.begin());
			while (!out.empty() && out.back() == ' ') out.pop_back();
			return out;
		}
	}

	const char* GetSchoolName(RuneSchool a_school) noexcept
	{
		const auto idx = static_cast<std::size_t>(a_school);
		return idx < kSchoolIds.size() ? kSchoolIds[idx] : "ritual";
	}

	const char* GetSchoolDisplayName(RuneSchool a_school) noexcept
	{
		const auto idx = static_cast<std::size_t>(a_school);
		return idx < kSchoolLabels.size() ? kSchoolLabels[idx] : "Ritual";
	}

	void Config::ResetDefaults()
	{
		settings_ = Settings{};
		settings_.schools[static_cast<std::size_t>(RuneSchool::kFire)].tint = { 0.5229759f, 0.2764792f, 0.1121480f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kFire)].scaleMult = 1.16f;
		settings_.schools[static_cast<std::size_t>(RuneSchool::kFrost)].tint = { 0.45f, 0.90f, 1.0f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kShock)].tint = { 0.65f, 0.55f, 1.0f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kRestoration)].tint = { 1.0f, 0.85f, 0.45f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kSun)].tint = { 1.0f, 0.90f, 0.35f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kConjuration)].tint = { 1.0f, 0.30f, 0.55f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kNecromancy)].tint = { 0.72f, 0.38f, 1.0f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kAlteration)].tint = { 0.35f, 0.95f, 0.88f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kIllusion)].tint = { 1.0f, 0.45f, 0.78f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kPoison)].tint = { 0.45f, 1.0f, 0.30f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kWard)].tint = { 0.45f, 0.75f, 1.0f };
		settings_.schools[static_cast<std::size_t>(RuneSchool::kRitual)].tint = { 1.0f, 0.78f, 0.35f };
		for (auto& sv : settings_.schools) {
			sv.innerTint = sv.tint;
		}
	}

	void Config::ApplyLogLevel() const
	{
		switch (settings_.logLevel) {
		case 0:
			spdlog::set_level(spdlog::level::trace);
			break;
		case 1:
			spdlog::set_level(spdlog::level::debug);
			break;
		case 3:
			spdlog::set_level(spdlog::level::warn);
			break;
		default:
			spdlog::set_level(spdlog::level::info);
			break;
		}
	}

	bool Config::LoadFromFile(const std::filesystem::path& a_path)
	{
		if (!std::filesystem::exists(a_path)) {
			return false;
		}
		ResetDefaults();

		try {
			std::ifstream in(a_path);
			nlohmann::json j;
			in >> j;

			auto getBool = [&](const char* k, bool& dst) {
				if (j.contains(k) && j[k].is_boolean()) dst = j[k].get<bool>();
			};
			auto getFloat = [&](const char* k, float& dst) {
				if (j.contains(k) && j[k].is_number()) dst = j[k].get<float>();
			};
			auto getInt = [&](const char* k, int& dst) {
				if (j.contains(k) && j[k].is_number_integer()) dst = j[k].get<int>();
			};
			auto getVec3 = [&](const char* k, std::array<float, 3>& dst) {
				if (j.contains(k) && j[k].is_array() && j[k].size() == 3) {
					for (std::size_t i = 0; i < 3; ++i) {
						if (j[k][i].is_number()) dst[i] = j[k][i].get<float>();
					}
				}
			};

			getBool("enabled", settings_.enabled);
			getBool("showOnPlayer", settings_.showOnPlayer);
			getBool("showOnNPCs", settings_.showOnNPCs);
			getBool("showInFirstPerson", settings_.showInFirstPerson);
			getBool("showInThirdPerson", settings_.showInThirdPerson);
			getBool("showOnLeftHand", settings_.showOnLeftHand);
			getBool("showOnRightHand", settings_.showOnRightHand);
			getBool("showWhileReady", settings_.showWhileReady);
			getBool("hideWhenSneaking", settings_.hideWhenSneaking);
			getBool("onlyInCombat", settings_.onlyInCombat);
			getBool("hideInDialogue", settings_.hideInDialogue);
			getBool("hideWhileMounted", settings_.hideWhileMounted);
			getBool("hideWhileSprinting", settings_.hideWhileSprinting);
			getBool("attachToHandBone", settings_.attachToHandBone);
			getBool("faceAimWhileCasting", settings_.faceAimWhileCasting);
			getBool("followPalmOnSelfAndBanish", settings_.followPalmOnSelfAndBanish);
			getBool("useCameraAimInThirdPerson", settings_.useCameraAimInThirdPerson);

			getInt("runeStyle", settings_.runeStyle);
			settings_.runeStyle = std::clamp(settings_.runeStyle, 0, 2);

			getFloat("firstPersonScale", settings_.firstPersonScale);
			getFloat("firstPersonCrosshairFade", settings_.firstPersonCrosshairFade);
			getFloat("thirdPersonScale", settings_.thirdPersonScale);
			getFloat("npcScale", settings_.npcScale);
			getFloat("dualCastScaleMult", settings_.dualCastScaleMult);
			getBool("scaleBySpellTier", settings_.scaleBySpellTier);
			getFloat("castLingerSeconds", settings_.castLingerSeconds);

			getVec3("firstPersonOffset", settings_.firstPersonOffset);
			if (!j.contains("leftFirstPersonOffset")) {
				settings_.leftFirstPersonOffset = { -settings_.firstPersonOffset[0], settings_.firstPersonOffset[1], settings_.firstPersonOffset[2] };
			} else {
				getVec3("leftFirstPersonOffset", settings_.leftFirstPersonOffset);
			}
			getVec3("thirdPersonOffset", settings_.thirdPersonOffset);
			if (!j.contains("leftThirdPersonOffset")) {
				settings_.leftThirdPersonOffset = { -settings_.thirdPersonOffset[0], settings_.thirdPersonOffset[1], settings_.thirdPersonOffset[2] };
			} else {
				getVec3("leftThirdPersonOffset", settings_.leftThirdPersonOffset);
			}
			getVec3("castingOffset", settings_.castingOffset);
			getVec3("selfCastOffset", settings_.selfCastOffset);
			getVec3("dualCastOffset", settings_.dualCastOffset);
			getVec3("rotationEulerDeg", settings_.rotationEulerDeg);
			getVec3("leftFirstPersonRotationEulerDeg", settings_.leftFirstPersonRotationEulerDeg);
			getVec3("thirdPersonRotationEulerDeg", settings_.thirdPersonRotationEulerDeg);
			getVec3("leftThirdPersonRotationEulerDeg", settings_.leftThirdPersonRotationEulerDeg);
			getFloat("layerGap", settings_.layerGap);

			getFloat("outerSpinDegPerSec", settings_.outerSpinDegPerSec);
			getFloat("innerSpinDegPerSec", settings_.innerSpinDegPerSec);
			getFloat("castSpinBoost", settings_.castSpinBoost);
			getFloat("pulseSpeed", settings_.pulseSpeed);
			getFloat("pulseAmount", settings_.pulseAmount);

			getFloat("glowIntensity", settings_.glowIntensity);
			getFloat("opacity", settings_.opacity);
			getFloat("fadeSpeed", settings_.fadeSpeed);
			getFloat("transformBlendSpeed", settings_.transformBlendSpeed);
			getFloat("castPoseHoldSeconds", settings_.castPoseHoldSeconds);
			getBool("useCustomTint", settings_.useCustomTint);
			getBool("separateLayerColors", settings_.separateLayerColors);

			getBool("enableGroundCircle", settings_.enableGroundCircle);
			getBool("groundCircleWhileReady", settings_.groundCircleWhileReady);
			getFloat("groundCircleScale", settings_.groundCircleScale);
			getFloat("groundCircleHeightOffset", settings_.groundCircleHeightOffset);
			getFloat("groundCircleSpinMult", settings_.groundCircleSpinMult);

			getBool("enablePointLight", settings_.enablePointLight);
			getFloat("pointLightRadius", settings_.pointLightRadius);
			getFloat("pointLightIntensity", settings_.pointLightIntensity);
			getFloat("pointLightCastBoost", settings_.pointLightCastBoost);

			getBool("enableParticles", settings_.enableParticles);
			getBool("particlesOnNPCs", settings_.particlesOnNPCs);
			getInt("particleCount", settings_.particleCount);
			settings_.particleCount = std::clamp(settings_.particleCount, 1, 24);
			getFloat("particleScale", settings_.particleScale);
			getFloat("particleSpeed", settings_.particleSpeed);
			getFloat("particleGlow", settings_.particleGlow);
			getFloat("particleCastBoost", settings_.particleCastBoost);

			getFloat("maxNPCDistance", settings_.maxNPCDistance);
			getInt("logLevel", settings_.logLevel);

			if (j.contains("schools") && j["schools"].is_object()) {
				const auto& sj = j["schools"];
				for (std::size_t i = 0; i < static_cast<std::size_t>(RuneSchool::kCount); ++i) {
					const char* name = kSchoolIds[i];
					if (sj.contains(name) && sj[name].is_object()) {
						const auto& entry = sj[name];
						if (entry.contains("tint") && entry["tint"].is_array() && entry["tint"].size() == 3) {
							for (std::size_t c = 0; c < 3; ++c) {
								settings_.schools[i].tint[c] = entry["tint"][c].get<float>();
							}
							settings_.schools[i].innerTint = settings_.schools[i].tint;
						}
						if (entry.contains("innerTint") && entry["innerTint"].is_array() && entry["innerTint"].size() == 3) {
							for (std::size_t c = 0; c < 3; ++c) {
								settings_.schools[i].innerTint[c] = entry["innerTint"][c].get<float>();
							}
						}
						if (entry.contains("scaleMult") && entry["scaleMult"].is_number()) {
							settings_.schools[i].scaleMult = entry["scaleMult"].get<float>();
						}
						if (entry.contains("glowMult") && entry["glowMult"].is_number()) {
							settings_.schools[i].glowMult = entry["glowMult"].get<float>();
						}
					}
				}
			}
			ApplyLogLevel();
			spdlog::info("Loaded configuration from {}", a_path.string());
			return true;
		} catch (const std::exception& e) {
			spdlog::error("Failed to parse config {}: {}", a_path.string(), e.what());
			ApplyLogLevel();
			return false;
		}
	}

	bool Config::SaveToFile(const std::filesystem::path& a_path) const
	{
		try {
			std::filesystem::create_directories(a_path.parent_path());

			nlohmann::json j;
			j["enabled"] = settings_.enabled;
			j["showOnPlayer"] = settings_.showOnPlayer;
			j["showOnNPCs"] = settings_.showOnNPCs;
			j["showInFirstPerson"] = settings_.showInFirstPerson;
			j["showInThirdPerson"] = settings_.showInThirdPerson;
			j["showOnLeftHand"] = settings_.showOnLeftHand;
			j["showOnRightHand"] = settings_.showOnRightHand;
			j["showWhileReady"] = settings_.showWhileReady;
			j["hideWhenSneaking"] = settings_.hideWhenSneaking;
			j["onlyInCombat"] = settings_.onlyInCombat;
			j["hideInDialogue"] = settings_.hideInDialogue;
			j["hideWhileMounted"] = settings_.hideWhileMounted;
			j["hideWhileSprinting"] = settings_.hideWhileSprinting;
			j["attachToHandBone"] = settings_.attachToHandBone;
			j["faceAimWhileCasting"] = settings_.faceAimWhileCasting;
			j["followPalmOnSelfAndBanish"] = settings_.followPalmOnSelfAndBanish;
			j["useCameraAimInThirdPerson"] = settings_.useCameraAimInThirdPerson;
			j["runeStyle"] = settings_.runeStyle;

			j["firstPersonScale"] = settings_.firstPersonScale;
			j["firstPersonCrosshairFade"] = settings_.firstPersonCrosshairFade;
			j["thirdPersonScale"] = settings_.thirdPersonScale;
			j["npcScale"] = settings_.npcScale;
			j["dualCastScaleMult"] = settings_.dualCastScaleMult;
			j["scaleBySpellTier"] = settings_.scaleBySpellTier;
			j["castLingerSeconds"] = settings_.castLingerSeconds;

			j["firstPersonOffset"] = settings_.firstPersonOffset;
			j["leftFirstPersonOffset"] = settings_.leftFirstPersonOffset;
			j["thirdPersonOffset"] = settings_.thirdPersonOffset;
			j["leftThirdPersonOffset"] = settings_.leftThirdPersonOffset;
			j["castingOffset"] = settings_.castingOffset;
			j["selfCastOffset"] = settings_.selfCastOffset;
			j["dualCastOffset"] = settings_.dualCastOffset;
			j["rotationEulerDeg"] = settings_.rotationEulerDeg;
			j["leftFirstPersonRotationEulerDeg"] = settings_.leftFirstPersonRotationEulerDeg;
			j["thirdPersonRotationEulerDeg"] = settings_.thirdPersonRotationEulerDeg;
			j["leftThirdPersonRotationEulerDeg"] = settings_.leftThirdPersonRotationEulerDeg;
			j["layerGap"] = settings_.layerGap;

			j["outerSpinDegPerSec"] = settings_.outerSpinDegPerSec;
			j["innerSpinDegPerSec"] = settings_.innerSpinDegPerSec;
			j["castSpinBoost"] = settings_.castSpinBoost;
			j["pulseSpeed"] = settings_.pulseSpeed;
			j["pulseAmount"] = settings_.pulseAmount;

			j["glowIntensity"] = settings_.glowIntensity;
			j["opacity"] = settings_.opacity;
			j["fadeSpeed"] = settings_.fadeSpeed;
			j["transformBlendSpeed"] = settings_.transformBlendSpeed;
			j["castPoseHoldSeconds"] = settings_.castPoseHoldSeconds;
			j["useCustomTint"] = settings_.useCustomTint;
			j["separateLayerColors"] = settings_.separateLayerColors;

			j["enableGroundCircle"] = settings_.enableGroundCircle;
			j["groundCircleWhileReady"] = settings_.groundCircleWhileReady;
			j["groundCircleScale"] = settings_.groundCircleScale;
			j["groundCircleHeightOffset"] = settings_.groundCircleHeightOffset;
			j["groundCircleSpinMult"] = settings_.groundCircleSpinMult;

			j["enablePointLight"] = settings_.enablePointLight;
			j["pointLightRadius"] = settings_.pointLightRadius;
			j["pointLightIntensity"] = settings_.pointLightIntensity;
			j["pointLightCastBoost"] = settings_.pointLightCastBoost;

			j["enableParticles"] = settings_.enableParticles;
			j["particlesOnNPCs"] = settings_.particlesOnNPCs;
			j["particleCount"] = settings_.particleCount;
			j["particleScale"] = settings_.particleScale;
			j["particleSpeed"] = settings_.particleSpeed;
			j["particleGlow"] = settings_.particleGlow;
			j["particleCastBoost"] = settings_.particleCastBoost;

			j["maxNPCDistance"] = settings_.maxNPCDistance;
			j["logLevel"] = settings_.logLevel;

			nlohmann::json sj = nlohmann::json::object();
			for (std::size_t i = 0; i < static_cast<std::size_t>(RuneSchool::kCount); ++i) {
				sj[kSchoolIds[i]] = {
					{ "tint", settings_.schools[i].tint },
					{ "innerTint", settings_.schools[i].innerTint },
					{ "scaleMult", settings_.schools[i].scaleMult },
					{ "glowMult", settings_.schools[i].glowMult }
				};
			}
			j["schools"] = sj;

			std::ofstream out(a_path);
			out << j.dump(2) << '\n';
			spdlog::info("Saved configuration to {}", a_path.string());
			return true;
		} catch (const std::exception& e) {
			spdlog::error("Failed to save config {}: {}", a_path.string(), e.what());
			return false;
		}
	}

	void Config::Load()
	{
		const auto path = GetConfigPath();
		if (!std::filesystem::exists(path)) {
			ResetDefaults();
			spdlog::info("Config not found at {}, creating defaults.", path.string());
			Save();
			ApplyLogLevel();
			return;
		}
		LoadFromFile(path);
	}

	void Config::Save() const
	{
		SaveToFile(GetConfigPath());
	}

	std::vector<std::string> Config::ListPresets() const
	{
		std::vector<std::string> names;
		const auto dir = GetPresetsDir();
		std::error_code ec;
		if (!std::filesystem::exists(dir, ec)) {
			return names;
		}
		for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
			if (!entry.is_regular_file()) {
				continue;
			}
			const auto& p = entry.path();
			if (p.extension() == ".json") {
				names.push_back(p.stem().string());
			}
		}
		std::sort(names.begin(), names.end());
		return names;
	}

	bool Config::LoadPreset(const std::string& a_name)
	{
		const auto clean = SanitizePresetName(a_name);
		if (clean.empty()) {
			return false;
		}
		const auto presetPath = GetPresetsDir() / (clean + ".json");
		if (!LoadFromFile(presetPath)) {
			return false;
		}
		Save();
		return true;
	}

	bool Config::SavePreset(const std::string& a_name) const
	{
		const auto clean = SanitizePresetName(a_name);
		if (clean.empty()) {
			return false;
		}
		const auto presetPath = GetPresetsDir() / (clean + ".json");
		return SaveToFile(presetPath);
	}

	bool Config::DeletePreset(const std::string& a_name) const
	{
		const auto clean = SanitizePresetName(a_name);
		if (clean.empty()) {
			return false;
		}
		const auto presetPath = GetPresetsDir() / (clean + ".json");
		std::error_code ec;
		return std::filesystem::remove(presetPath, ec);
	}
}

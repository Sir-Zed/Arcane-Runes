#include "MenuUI.h"

#include "Config.h"
#include "RuneManager.h"

#include "SKSEMenuFramework.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ArcaneRunes
{
	namespace
	{
		namespace ImGui = ImGuiMCP;
		using ImVec4 = ImGuiMCP::ImVec4;

		float WrapDeg180(float a_deg) noexcept
		{
			float v = std::fmod(a_deg + 180.0f, 360.0f);
			if (v < 0.0f) {
				v += 360.0f;
			}
			return v - 180.0f;
		}

		void RenderStyleSelector(Settings& a_cfg)
		{
			const char* styleItems[] = {
				"Classic Arcane (Default)",
				"Celestial Astral (Orbits)",
				"Minimalist Sigil (Clean)"
			};
			ImGui::SetNextItemWidth(260.0f);
			ImGui::Combo("Rune Texture Style", &a_cfg.runeStyle, styleItems, 3);
		}

		void RenderPresetManager()
		{
			static std::vector<std::string> cachedPresets;
			static bool                     initialized = false;
			static int                      selectedIdx = 0;
			static char                     newPresetName[64] = "MyPreset";
			static std::string              statusMsg;

			auto refreshList = []() {
				cachedPresets = Config::GetSingleton().ListPresets();
				if (selectedIdx >= static_cast<int>(cachedPresets.size())) {
					selectedIdx = std::max(0, static_cast<int>(cachedPresets.size()) - 1);
				}
			};

			if (!initialized) {
				refreshList();
				initialized = true;
			}

			ImGui::TextUnformatted("Presets / Profiles (Data/SKSE/Plugins/ArcaneRunes_Presets)");
			ImGui::Separator();

			if (!cachedPresets.empty()) {
				std::vector<const char*> ptrs;
				ptrs.reserve(cachedPresets.size());
				for (const auto& s : cachedPresets) {
					ptrs.push_back(s.c_str());
				}
				ImGui::SetNextItemWidth(240.0f);
				ImGui::Combo("Profile", &selectedIdx, ptrs.data(), static_cast<int>(ptrs.size()));
				ImGui::SameLine();
				if (ImGui::Button("Load Profile")) {
					const auto& name = cachedPresets[selectedIdx];
					if (Config::GetSingleton().LoadPreset(name)) {
						RuneManager::GetSingleton().ResetAll();
						RuneManager::GetSingleton().ApplyMaterialSettingsToAll();
						statusMsg = "Loaded profile '" + name + "'";
					} else {
						statusMsg = "Failed to load '" + name + "'";
					}
				}
				ImGui::SameLine();
				if (ImGui::Button("Delete Profile")) {
					const auto name = cachedPresets[selectedIdx];
					if (Config::GetSingleton().DeletePreset(name)) {
						statusMsg = "Deleted profile '" + name + "'";
						refreshList();
					} else {
						statusMsg = "Could not delete '" + name + "'";
					}
				}
				ImGui::SameLine();
				if (ImGui::Button("Refresh")) {
					refreshList();
				}
			} else {
				ImGui::TextDisabled("No saved presets yet. Enter a name below and click Save As Preset.");
				ImGui::SameLine();
				if (ImGui::Button("Refresh")) {
					refreshList();
				}
			}

			ImGui::SetNextItemWidth(240.0f);
			ImGui::InputText("New Profile Name", newPresetName, sizeof(newPresetName));
			ImGui::SameLine();
			if (ImGui::Button("Save As Preset")) {
				if (Config::GetSingleton().SavePreset(newPresetName)) {
					statusMsg = std::string("Saved preset '") + newPresetName + "'";
					refreshList();
					for (std::size_t i = 0; i < cachedPresets.size(); ++i) {
						if (cachedPresets[i] == newPresetName) {
							selectedIdx = static_cast<int>(i);
							break;
						}
					}
				} else {
					statusMsg = "Invalid preset name (use letters/numbers/_/-).";
				}
			}

			if (!statusMsg.empty()) {
				ImGui::TextColored(ImVec4(0.55f, 0.95f, 0.65f, 1.0f), "%s", statusMsg.c_str());
			}
		}

		void RenderLivePreviewBar(Settings& a_cfg)
		{
			const char* previewItems[] = {
				"Normal Gameplay (Off)",
				"Preview: Hands Idle (Ready)",
				"Preview: Single-Hand Casting",
				"Preview: Dual Casting (Center)",
				"Preview: Master Ground Circle"
			};
			ImGui::SetNextItemWidth(260.0f);
			ImGui::Combo("Live Preview Mode", &a_cfg.livePreviewMode, previewItems, 5);
			if (a_cfg.livePreviewMode != 0) {
				ImGui::SameLine();
				if (ImGui::Button("Exit Preview")) {
					a_cfg.livePreviewMode = 0;
				}
				ImGui::TextColored(
					ImVec4(1.0f, 0.85f, 0.30f, 1.0f),
					"Preview active: sliders update your character live behind the menu. Switch to Normal Gameplay when finished.");
			}
		}

		void __stdcall RenderGeneralPage()
		{
			auto& cfg = Config::GetSingleton().Get();

			ImGui::TextColored(ImVec4(0.95f, 0.78f, 0.35f, 1.0f), "Arcane Runes - Core & Placement");
			ImGui::Separator();

			RenderLivePreviewBar(cfg);
			RenderStyleSelector(cfg);
			ImGui::Spacing();

			RenderPresetManager();
			ImGui::Spacing();

			ImGui::Checkbox("Enable Arcane Runes", &cfg.enabled);
			ImGui::SameLine();
			ImGui::Checkbox("Show While Hands Ready (Idle)", &cfg.showWhileReady);

			ImGui::Spacing();
			ImGui::Columns(2, nullptr, false);
			ImGui::Checkbox("Show on Player", &cfg.showOnPlayer);
			ImGui::Checkbox("Show in 1st Person", &cfg.showInFirstPerson);
			ImGui::Checkbox("Show Left Hand", &cfg.showOnLeftHand);
			ImGui::NextColumn();
			ImGui::Checkbox("Show on NPCs", &cfg.showOnNPCs);
			ImGui::Checkbox("Show in 3rd Person", &cfg.showInThirdPerson);
			ImGui::Checkbox("Show Right Hand", &cfg.showOnRightHand);
			ImGui::Columns(1);

			ImGui::Columns(2, nullptr, false);
			ImGui::Checkbox("Hide While Sneaking (Player)", &cfg.hideWhenSneaking);
			ImGui::Checkbox("Only Show in Combat (Player)", &cfg.onlyInCombat);
			ImGui::Checkbox("Hide in Dialogue / Menus", &cfg.hideInDialogue);
			ImGui::NextColumn();
			ImGui::Checkbox("Hide While Mounted", &cfg.hideWhileMounted);
			ImGui::Checkbox("Hide While Sprinting", &cfg.hideWhileSprinting);
			ImGui::Checkbox("Use Camera Aim in 3rd Person (TDM)", &cfg.useCameraAimInThirdPerson);
			ImGui::Columns(1);

			ImGui::Checkbox("Scale Size by Spell Tier (Novice -> Master)", &cfg.scaleBySpellTier);
			ImGui::Checkbox("Attach to Hand Bone (Recommended)", &cfg.attachToHandBone);
			ImGui::Checkbox("Face Aim Direction While Casting (Flames/Bolts)", &cfg.faceAimWhileCasting);
			ImGui::Checkbox("Follow Palm on Healing / Self / Conjure / Banish", &cfg.followPalmOnSelfAndBanish);

			ImGui::Spacing();
			ImGui::TextUnformatted("Scale, Linger & Range");
			ImGui::Separator();
			ImGui::SliderFloat("1st-Person Scale", &cfg.firstPersonScale, 0.15f, 2.50f, "%.2f");
			ImGui::SliderFloat("1P Casting Opacity (Crosshair Clarity)", &cfg.firstPersonCrosshairFade, 0.15f, 1.00f, "%.2f");
			ImGui::SliderFloat("3rd-Person Scale", &cfg.thirdPersonScale, 0.25f, 3.00f, "%.2f");
			ImGui::SliderFloat("NPC Scale", &cfg.npcScale, 0.25f, 3.00f, "%.2f");
			ImGui::SliderFloat("Dual-Cast Scale Mult", &cfg.dualCastScaleMult, 0.80f, 2.50f, "%.2f");
			ImGui::SliderFloat("Post-Cast Linger (sec)", &cfg.castLingerSeconds, 0.0f, 2.0f, "%.2f s");
			ImGui::SliderFloat("Max NPC Distance", &cfg.maxNPCDistance, 500.0f, 6000.0f, "%.0f");

			ImGui::Spacing();
			ImGui::TextUnformatted("Master Two-Handed Ground Magic Circle");
			ImGui::Separator();
			ImGui::Checkbox("Enable Master Ground Circle", &cfg.enableGroundCircle);
			ImGui::SameLine();
			ImGui::Checkbox("Show Ground Circle Idle (Ready)", &cfg.groundCircleWhileReady);
			ImGui::SliderFloat("Ground Circle Scale", &cfg.groundCircleScale, 2.0f, 12.0f, "%.2f");
			ImGui::SliderFloat("Ground Circle Height Offset", &cfg.groundCircleHeightOffset, 0.0f, 20.0f, "%.2f");
			ImGui::SliderFloat("Ground Circle Spin Mult", &cfg.groundCircleSpinMult, 0.10f, 3.00f, "%.2fx");

			ImGui::Spacing();
			ImGui::TextUnformatted("Casting & Dual-Cast Aim-Space Offsets");
			ImGui::Separator();
			ImGui::TextWrapped("When 'Face Aim Direction While Casting' is ON, X = Left/Right outward, Y = Forward toward crosshair, Z = Up.");
			ImGui::SliderFloat3("Active Cast Offset (X,Y,Z)", cfg.castingOffset.data(), -20.0f, 20.0f, "%.2f");
			ImGui::SliderFloat3("Self / Palm Cast Offset (X,Y,Z)", cfg.selfCastOffset.data(), -20.0f, 20.0f, "%.2f");
			ImGui::SliderFloat3("Dual-Cast Center Offset (X,Y,Z)", cfg.dualCastOffset.data(), -20.0f, 20.0f, "%.2f");

			ImGui::Spacing();
			ImGui::TextUnformatted("1st-Person Hand Placement (Right & Left Independent)");
			ImGui::Separator();
			ImGui::SliderFloat3("1P Right Offset (X,Y,Z)", cfg.firstPersonOffset.data(), -20.0f, 20.0f, "%.2f");
			ImGui::SliderFloat3("1P Right Idle Tilt (deg)", cfg.rotationEulerDeg.data(), -180.0f, 180.0f, "%.1f");
			ImGui::SliderFloat3("1P Left Offset (X,Y,Z)", cfg.leftFirstPersonOffset.data(), -20.0f, 20.0f, "%.2f");
			ImGui::SliderFloat3("1P Left Idle Tilt (deg)", cfg.leftFirstPersonRotationEulerDeg.data(), -180.0f, 180.0f, "%.1f");
			if (ImGui::Button("Mirror 1P Right -> Left")) {
				cfg.leftFirstPersonOffset = { -cfg.firstPersonOffset[0], cfg.firstPersonOffset[1], cfg.firstPersonOffset[2] };
				cfg.leftFirstPersonRotationEulerDeg = {
					cfg.rotationEulerDeg[0],
					-cfg.rotationEulerDeg[1],
					WrapDeg180(cfg.rotationEulerDeg[2] + 180.0f)
				};
			}
			ImGui::SameLine();
			if (ImGui::Button("Flip 1P Left 180 deg")) {
				cfg.leftFirstPersonRotationEulerDeg[1] = WrapDeg180(cfg.leftFirstPersonRotationEulerDeg[1] + 180.0f);
			}

			ImGui::Spacing();
			ImGui::TextUnformatted("3rd-Person & NPC Placement (Right & Left Independent)");
			ImGui::Separator();
			ImGui::SliderFloat3("3P Right Offset (X,Y,Z)", cfg.thirdPersonOffset.data(), -20.0f, 20.0f, "%.2f");
			ImGui::SliderFloat3("3P Right Idle Tilt (deg)", cfg.thirdPersonRotationEulerDeg.data(), -180.0f, 180.0f, "%.1f");
			ImGui::SliderFloat3("3P Left Offset (X,Y,Z)", cfg.leftThirdPersonOffset.data(), -20.0f, 20.0f, "%.2f");
			ImGui::SliderFloat3("3P Left Idle Tilt (deg)", cfg.leftThirdPersonRotationEulerDeg.data(), -180.0f, 180.0f, "%.1f");
			if (ImGui::Button("Mirror 3P Right -> Left")) {
				cfg.leftThirdPersonOffset = { -cfg.thirdPersonOffset[0], cfg.thirdPersonOffset[1], cfg.thirdPersonOffset[2] };
				cfg.leftThirdPersonRotationEulerDeg = {
					cfg.thirdPersonRotationEulerDeg[0],
					-cfg.thirdPersonRotationEulerDeg[1],
					WrapDeg180(cfg.thirdPersonRotationEulerDeg[2] + 180.0f)
				};
			}
			ImGui::SameLine();
			if (ImGui::Button("Flip 3P Left 180 deg")) {
				cfg.leftThirdPersonRotationEulerDeg[1] = WrapDeg180(cfg.leftThirdPersonRotationEulerDeg[1] + 180.0f);
			}

			ImGui::Spacing();
			ImGui::SliderFloat("2-Layer Separation Gap", &cfg.layerGap, -5.0f, 5.0f, "%.2f");

			ImGui::Spacing();
			if (ImGui::Button("Save Settings")) {
				Config::GetSingleton().Save();
			}
			ImGui::SameLine();
			if (ImGui::Button("Reload from JSON")) {
				Config::GetSingleton().Load();
				RuneManager::GetSingleton().ResetAll();
				RuneManager::GetSingleton().ApplyMaterialSettingsToAll();
			}
			ImGui::SameLine();
			if (ImGui::Button("Reset Defaults")) {
				Config::GetSingleton().ResetDefaults();
				RuneManager::GetSingleton().ResetAll();
				RuneManager::GetSingleton().ApplyMaterialSettingsToAll();
				Config::GetSingleton().Save();
			}

			RuneManager::GetSingleton().RefreshLiveMenu();
		}

		void __stdcall RenderAnimationGlowPage()
		{
			auto& cfg = Config::GetSingleton().Get();
			bool matChanged = false;

			ImGui::TextColored(ImVec4(0.55f, 0.88f, 1.0f, 1.0f), "2-Layer Animation & ENB Glow");
			ImGui::Separator();

			RenderLivePreviewBar(cfg);
			ImGui::Spacing();

			ImGui::SliderFloat("Outer Ring Spin (deg/s)", &cfg.outerSpinDegPerSec, -360.0f, 360.0f, "%.1f");
			ImGui::SliderFloat("Inner Ring Spin (deg/s)", &cfg.innerSpinDegPerSec, -360.0f, 360.0f, "%.1f");
			ImGui::SliderFloat("Active Cast Spin Boost", &cfg.castSpinBoost, 1.0f, 5.0f, "%.2fx");

			ImGui::Spacing();
			ImGui::SliderFloat("Pulse Speed", &cfg.pulseSpeed, 0.0f, 10.0f, "%.2f");
			ImGui::SliderFloat("Pulse Amplitude", &cfg.pulseAmount, 0.0f, 0.35f, "%.3f");
			ImGui::SliderFloat("Fade In/Out Speed", &cfg.fadeSpeed, 1.0f, 30.0f, "%.1f");
			ImGui::SliderFloat("Position/Rotation Transition Speed", &cfg.transformBlendSpeed, 2.0f, 40.0f, "%.1f");
			ImGui::SliderFloat("Bolt Release Aim Hold (sec)", &cfg.castPoseHoldSeconds, 0.0f, 0.80f, "%.2f s");

			ImGui::Spacing();
			ImGui::TextUnformatted("Shader / ENB Brightness");
			ImGui::Separator();
			matChanged |= ImGui::SliderFloat("Glow Intensity (Emissive Scale)", &cfg.glowIntensity, 0.2f, 6.0f, "%.2f");
			matChanged |= ImGui::SliderFloat("Master Opacity", &cfg.opacity, 0.1f, 1.0f, "%.2f");

			ImGui::Spacing();
			ImGui::TextUnformatted("Dynamic Real-Time ENB / World Point Light");
			ImGui::Separator();
			ImGui::Checkbox("Cast Dynamic Colored Light from Hands", &cfg.enablePointLight);
			ImGui::SliderFloat("Light Radius", &cfg.pointLightRadius, 50.0f, 600.0f, "%.0f");
			ImGui::SliderFloat("Light Intensity", &cfg.pointLightIntensity, 0.1f, 5.0f, "%.2f");
			ImGui::SliderFloat("Casting Light Boost", &cfg.pointLightCastBoost, 1.0f, 4.0f, "%.2fx");

			ImGui::Spacing();
			ImGui::TextUnformatted("Themed Rune Particle Effects (All 12 Schools)");
			ImGui::Separator();
			ImGui::Checkbox("Enable Rune Particles", &cfg.enableParticles);
			ImGui::SameLine();
			ImGui::Checkbox("Particles on NPCs", &cfg.particlesOnNPCs);
			ImGui::SliderInt("Particle Count (Player)", &cfg.particleCount, 1, 24);
			ImGui::SliderFloat("Particle Size", &cfg.particleScale, 0.25f, 2.50f, "%.2fx");
			ImGui::SliderFloat("Particle Speed", &cfg.particleSpeed, 0.25f, 3.00f, "%.2fx");
			matChanged |= ImGui::SliderFloat("Particle Glow", &cfg.particleGlow, 0.20f, 5.00f, "%.2f");
			ImGui::SliderFloat("Casting Particle Boost", &cfg.particleCastBoost, 1.00f, 4.00f, "%.2fx");

			if (matChanged) {
				RuneManager::GetSingleton().ApplyMaterialSettingsToAll();
			}

			ImGui::Spacing();
			if (ImGui::Button("Save Settings")) {
				Config::GetSingleton().Save();
			}

			RuneManager::GetSingleton().RefreshLiveMenu();
		}

		void __stdcall RenderColorsDebugPage()
		{
			auto& cfg = Config::GetSingleton().Get();
			bool matChanged = false;

			ImGui::TextColored(ImVec4(0.85f, 0.65f, 1.0f, 1.0f), "RGB Texture Colors & Live Diagnostics");
			ImGui::Separator();

			RenderLivePreviewBar(cfg);
			RenderStyleSelector(cfg);
			ImGui::Spacing();

			const bool tintToggled = ImGui::Checkbox("Use Custom RGB Texture Colors (White Base)", &cfg.useCustomTint);
			ImGui::SameLine();
			const bool splitToggled = ImGui::Checkbox("Separate Outer & Inner Colors", &cfg.separateLayerColors);
			ImGui::TextWrapped("Custom RGB switches to white-luminance textures; Separate Colors lets you set a different RGB color for the Inner Core.");
			if (tintToggled || splitToggled) {
				matChanged = true;
			}

			if (ImGui::TreeNodeEx("Per-School Customization", ImGuiMCP::ImGuiTreeNodeFlags_DefaultOpen)) {
				for (std::size_t i = 0; i < static_cast<std::size_t>(RuneSchool::kCount); ++i) {
					const auto school = static_cast<RuneSchool>(i);
					auto& sv = cfg.schools[i];
					ImGui::PushID(static_cast<int>(i));

					if (cfg.useCustomTint) {
						if (cfg.separateLayerColors) {
							matChanged |= ImGui::ColorEdit3("Outer", sv.tint.data(), ImGuiMCP::ImGuiColorEditFlags_NoInputs);
							ImGui::SameLine();
							matChanged |= ImGui::ColorEdit3(GetSchoolDisplayName(school), sv.innerTint.data(), ImGuiMCP::ImGuiColorEditFlags_NoInputs);
							ImGui::SameLine();
							if (ImGui::Button("Match")) {
								sv.innerTint = sv.tint;
								matChanged = true;
							}
						} else {
							ImGui::SetNextItemWidth(215.0f);
							matChanged |= ImGui::ColorEdit3(GetSchoolDisplayName(school), sv.tint.data());
						}
					} else {
						ImGui::Text("%-16s", GetSchoolDisplayName(school));
					}
					ImGui::SameLine();

					ImGui::SetNextItemWidth(90.0f);
					ImGui::SliderFloat("Scale", &sv.scaleMult, 0.4f, 2.0f, "%.2f");
					ImGui::SameLine();
					ImGui::SetNextItemWidth(90.0f);
					matChanged |= ImGui::SliderFloat("Glow", &sv.glowMult, 0.2f, 3.0f, "%.2f");

					ImGui::PopID();
				}
				ImGui::TreePop();
			}

			if (matChanged) {
				RuneManager::GetSingleton().ApplyMaterialSettingsToAll();
			}

			ImGui::Spacing();
			if (ImGui::Button("Save Settings")) {
				Config::GetSingleton().Save();
			}

			ImGui::Spacing();
			ImGui::TextUnformatted("Debug Logging & Live State");
			ImGui::Separator();
			const char* logItems[] = { "Trace", "Debug", "Info", "Warn" };
			if (ImGui::Combo("Log Level", &cfg.logLevel, logItems, 4)) {
				Config::GetSingleton().ApplyLogLevel();
			}
			ImGui::SameLine();
			if (ImGui::Button("Reset Active Runes")) {
				RuneManager::GetSingleton().ResetAll();
			}

			RuneManager::GetSingleton().RefreshLiveMenu();

			const auto t = RuneManager::GetSingleton().GetTelemetry();
			ImGui::Text("Camera: %s  |  1P 3D: %s  |  3P 3D: %s",
				t.inFirstPerson ? "First Person" : "Third Person",
				t.has1P3D ? "Loaded" : "Null",
				t.has3P3D ? "Loaded" : "Null");
			ImGui::Text("Active Runes: %zu  |  Cached Meshes: %zu  |  Failed Meshes: %zu",
				t.activeRuneCount, t.cachedMeshes, t.failedMeshes);

			ImGui::Text("Left Hand:  [%s] -> %s (State %d, Dual=%s, Visible=%s, Node=%s)",
				t.leftHand.spellName.c_str(),
				GetSchoolDisplayName(t.leftHand.school),
				t.leftHand.casterState,
				t.leftHand.dualCast ? "Y" : "N",
				t.leftHand.runeVisible ? "Y" : "N",
				t.leftHand.attachNodeName.c_str());

			ImGui::Text("Right Hand: [%s] -> %s (State %d, Dual=%s, Visible=%s, Node=%s)",
				t.rightHand.spellName.c_str(),
				GetSchoolDisplayName(t.rightHand.school),
				t.rightHand.casterState,
				t.rightHand.dualCast ? "Y" : "N",
				t.rightHand.runeVisible ? "Y" : "N",
				t.rightHand.attachNodeName.c_str());

			if (!t.lastError.empty()) {
				ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "Last Error: %s", t.lastError.c_str());
			}
		}
	}

	void MenuUI::Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			spdlog::warn("SKSEMenuFramework.dll not detected; in-game UI disabled (ArcaneRunes.json still active).");
			return;
		}

		SKSEMenuFramework::SetSection("Arcane Runes");
		SKSEMenuFramework::AddSectionItem("General & Placement", RenderGeneralPage);
		SKSEMenuFramework::AddSectionItem("Animation & Glow", RenderAnimationGlowPage);
		SKSEMenuFramework::AddSectionItem("Colors & Debug", RenderColorsDebugPage);
		spdlog::info("Registered Arcane Runes pages in SKSE Menu Framework v3.");
	}
}

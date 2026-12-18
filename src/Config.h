#pragma once

namespace ArcaneRunes
{
	enum class RuneSchool : std::uint8_t
	{
		kFire = 0,
		kFrost,
		kShock,
		kRestoration,
		kSun,
		kConjuration,
		kNecromancy,
		kAlteration,
		kIllusion,
		kPoison,
		kWard,
		kRitual,
		kCount
	};

	struct SchoolVisual
	{
		std::array<float, 3> tint{ 1.0f, 1.0f, 1.0f };
		std::array<float, 3> innerTint{ 1.0f, 1.0f, 1.0f };
		float                scaleMult{ 1.0f };
		float                glowMult{ 1.0f };
	};

	struct Settings
	{
		bool enabled{ true };
		bool showOnPlayer{ true };
		bool showOnNPCs{ true };
		bool showInFirstPerson{ true };
		bool showInThirdPerson{ true };
		bool showOnLeftHand{ true };
		bool showOnRightHand{ true };
		bool showWhileReady{ false };
		bool hideWhenSneaking{ false };
		bool onlyInCombat{ false };
		bool hideInDialogue{ true };
		bool hideWhileMounted{ false };
		bool hideWhileSprinting{ false };
		bool attachToHandBone{ true }; // true = NPC L/R Hand [LHnd/RHnd] (never cleared by ClearMagicNode), false = MagicNode
		bool faceAimWhileCasting{ true }; // Align rune plane to face aim direction during active cast
		bool followPalmOnSelfAndBanish{ true }; // Self/Healing & Turn/Banish windup hug the palm instead of forcing crosshair aim
		bool useCameraAimInThirdPerson{ true }; // TDM-friendly: face 3P crosshair/camera aim rather than body heading

		int   runeStyle{ 0 }; // 0 = Classic Arcane, 1 = Celestial Astral, 2 = Minimalist Sigil

		float firstPersonScale{ 0.77f };
		float firstPersonCrosshairFade{ 1.00f }; // Multiplier on 1P opacity while actively casting (0.15..1.0)
		float thirdPersonScale{ 1.10f };
		float npcScale{ 1.17f };
		float dualCastScaleMult{ 1.19f };
		bool  scaleBySpellTier{ true };
		float castLingerSeconds{ 0.96f };

		std::array<float, 3> firstPersonOffset{ 0.19f, -6.92f, 5.40f };
		std::array<float, 3> leftFirstPersonOffset{ -0.29f, -9.17f, 5.04f };
		std::array<float, 3> thirdPersonOffset{ 4.76f, -6.79f, 9.57f };
		std::array<float, 3> leftThirdPersonOffset{ -0.62f, -2.23f, 6.19f };
		std::array<float, 3> castingOffset{ -0.76f, 11.85f, 6.54f };
		std::array<float, 3> selfCastOffset{ 0.0f, 0.0f, 0.0f };
		std::array<float, 3> dualCastOffset{ 0.19f, 17.0f, 2.94f };
		std::array<float, 3> rotationEulerDeg{ -89.1f, 16.2f, 180.0f };
		std::array<float, 3> leftFirstPersonRotationEulerDeg{ -89.1f, -16.2f, 121.1f };
		std::array<float, 3> thirdPersonRotationEulerDeg{ -89.1f, 16.2f, -58.9f };
		std::array<float, 3> leftThirdPersonRotationEulerDeg{ -89.1f, -16.2f, 147.6f };
		float                layerGap{ 0.86f };

		float outerSpinDegPerSec{ 84.3f };
		float innerSpinDegPerSec{ -85.0f };
		float castSpinBoost{ 2.2f };
		float pulseSpeed{ 2.8f };
		float pulseAmount{ 0.07f };

		float glowIntensity{ 3.19f };
		float opacity{ 0.99f };
		float fadeSpeed{ 10.0f };
		float transformBlendSpeed{ 14.0f };
		float castPoseHoldSeconds{ 0.22f };
		bool  useCustomTint{ false };
		bool  separateLayerColors{ false };

		bool  enableGroundCircle{ true };
		bool  groundCircleWhileReady{ false };
		float groundCircleScale{ 6.50f };
		float groundCircleHeightOffset{ 2.50f };
		float groundCircleSpinMult{ 0.55f };

		bool  enablePointLight{ true };
		float pointLightRadius{ 551.0f };
		float pointLightIntensity{ 4.68f };
		float pointLightCastBoost{ 4.0f };

		bool  enableParticles{ true };
		bool  particlesOnNPCs{ true };
		int   particleCount{ 12 };
		float particleScale{ 1.0f };
		float particleSpeed{ 1.0f };
		float particleGlow{ 1.6f };
		float particleCastBoost{ 1.8f };

		float maxNPCDistance{ 2890.0f };
		int   logLevel{ 2 }; // 0=trace, 1=debug, 2=info, 3=warn

		// Runtime-only menu tuning helper (not persisted to JSON):
		// 0 = Normal Gameplay, 1 = Preview Idle Ready, 2 = Preview Single Cast, 3 = Preview Dual Cast, 4 = Preview Master Ground Circle
		int   livePreviewMode{ 0 };

		std::array<SchoolVisual, static_cast<std::size_t>(RuneSchool::kCount)> schools{};
	};

	[[nodiscard]] const char* GetSchoolName(RuneSchool a_school) noexcept;
	[[nodiscard]] const char* GetSchoolDisplayName(RuneSchool a_school) noexcept;

	class Config
	{
	public:
		static Config& GetSingleton()
		{
			static Config instance;
			return instance;
		}

		void Load();
		void Save() const;
		void ResetDefaults();
		void ApplyLogLevel() const;

		[[nodiscard]] std::vector<std::string> ListPresets() const;
		bool                                   LoadPreset(const std::string& a_name);
		bool                                   SavePreset(const std::string& a_name) const;
		bool                                   DeletePreset(const std::string& a_name) const;

		[[nodiscard]] Settings&       Get() noexcept { return settings_; }
		[[nodiscard]] const Settings& Get() const noexcept { return settings_; }

	private:
		Config() { ResetDefaults(); }
		bool LoadFromFile(const std::filesystem::path& a_path);
		bool SaveToFile(const std::filesystem::path& a_path) const;

		Settings settings_;
	};
}

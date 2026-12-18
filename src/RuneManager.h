#pragma once

#include "Config.h"
#include "SpellClassifier.h"

namespace ArcaneRunes
{
	struct HandTelemetry
	{
		std::string spellName{ "None" };
		RuneSchool  school{ RuneSchool::kRitual };
		int         casterState{ 0 };
		bool        dualCast{ false };
		bool        runeVisible{ false };
		bool        meshLoaded{ false };
		std::string attachNodeName{ "None" };
	};

	struct DebugTelemetry
	{
		bool          inFirstPerson{ false };
		bool          has1P3D{ false };
		bool          has3P3D{ false };
		std::size_t   activeRuneCount{ 0 };
		std::size_t   cachedMeshes{ 0 };
		std::size_t   failedMeshes{ 0 };
		HandTelemetry leftHand;
		HandTelemetry rightHand;
		std::string   lastError;
	};

	class RuneManager
	{
	public:
		static RuneManager& GetSingleton()
		{
			static RuneManager instance;
			return instance;
		}

		void Update(float a_delta);
		void RefreshLiveMenu();
		void ResetAll();
		void ApplyMaterialSettingsToAll();

		[[nodiscard]] DebugTelemetry GetTelemetry() const;

	private:
		RuneManager() = default;

		struct ActorHandKey
		{
			RE::FormID   actorId{ 0 };
			std::uint8_t hand{ 0 }; // 0 = left, 1 = right

			bool operator==(const ActorHandKey& a_rhs) const noexcept
			{
				return actorId == a_rhs.actorId && hand == a_rhs.hand;
			}
		};

		struct ActorHandKeyHash
		{
			std::size_t operator()(const ActorHandKey& a_key) const noexcept
			{
				return (static_cast<std::size_t>(a_key.actorId) << 2) ^ static_cast<std::size_t>(a_key.hand);
			}
		};

		struct ParticleSlot
		{
			RE::NiPointer<RE::NiNode> node;
			float phase{ 0.0f };
			float speed{ 1.0f };
			float radius{ 8.0f };
			float angle{ 0.0f };
			float angularVel{ 0.0f };
			float sizeSeed{ 1.0f };
			float spinAngle{ 0.0f };
			float spinVel{ 0.0f };
			float jitterSeed{ 0.0f };
		};

		struct ActiveRune
		{
			RE::ObjectRefHandle       actorHandle;
			RE::NiPointer<RE::NiNode> containerNode;
			RE::NiPointer<RE::NiNode> outerNode;
			RE::NiPointer<RE::NiNode> innerNode;
			RE::NiPointer<RE::NiPointLight> pointLight;
			std::vector<ParticleSlot> particles;
			RE::NiAVObject*           attachedRoot3D{ nullptr };
			RE::NiNode*           attachedParentNode{ nullptr };
			RuneSchool            school{ RuneSchool::kRitual };
			float                 outerAngleRad{ 0.0f };
			float                 innerAngleRad{ 0.0f };
			float                 pulsePhase{ 0.0f };
			float                 fadeAlpha{ 0.0f };
			float                 targetScale{ 1.0f };
			float                 lingerTimer{ 0.0f };
			float                 poseHoldTimer{ 0.0f };
			bool                  hasSmoothTransform{ false };
			RE::NiPoint3          smoothPos{ 0.0f, 0.0f, 0.0f };
			RE::NiQuaternion      smoothRot{ 1.0f, 0.0f, 0.0f, 0.0f };
			float                 smoothScale{ 0.01f };
			bool                  isPlayer{ false };
			bool                  isFirstPerson{ false };
			bool                  isDualCast{ false };
			bool                  isActivelyCasting{ false };
			bool                  isPalmPoseCast{ false };
			bool                  wantVisible{ false };
			bool                  attachedToHandBone{ true };
			bool                  usingTintMesh{ false };
			int                   runeStyle{ 0 };
			std::uint8_t          hand{ 1 }; // 0 = left, 1 = right, 2 = master ground circle
			float                 lastAlphaMult{ 1.0f };
		};

		RE::NiPointer<RE::NiNode> LoadTemplateMesh(RuneSchool a_school, bool a_isOuter, int a_style, bool a_useTint);
		RE::NiPointer<RE::NiNode> LoadTemplateParticle(RuneSchool a_school, bool a_useTint);
		void MakeUniqueMaterials(RE::NiNode* a_node) const;
		void ApplySchoolMaterial(RE::NiNode* a_node, RuneSchool a_school, int a_layerKind = 0, float a_alphaMult = 1.0f) const;
		void ClearParticles(ActiveRune& a_rune);
		void SyncParticles(ActiveRune& a_rune, float a_delta, const RE::NiMatrix3& a_containerWorldRot, const RE::NiPoint3& a_containerWorldPos);

		void UpdateActor(RE::Actor* a_actor, bool a_isPlayer, float a_delta);
		void UpdateGroundCircle(RE::Actor* a_actor, bool a_isPlayer, bool a_isFirstPerson, RE::NiAVObject* a_root3D, float a_delta);
		void UpdateHand(
			RE::Actor*                   a_actor,
			bool                         a_isPlayer,
			bool                         a_isFirstPerson,
			RE::NiAVObject*              a_root3D,
			std::uint8_t                 a_hand,
			RE::MagicSystem::CastingSource a_source,
			float                        a_delta);

		void DetachRune(ActiveRune& a_rune);
		bool AttachRune(ActiveRune& a_rune, RE::NiAVObject* a_root3D, std::uint8_t a_hand, RuneSchool a_school);
		void StepRuneTransform(ActiveRune& a_rune, float a_delta);

		std::unordered_map<std::string, RE::NiPointer<RE::NiNode>> meshCache_;
		std::unordered_map<std::string, bool>                      failedMeshPaths_;
		std::unordered_map<ActorHandKey, ActiveRune, ActorHandKeyHash> activeRunes_;

		mutable std::mutex telemetryMutex_;
		DebugTelemetry     telemetry_;
	};
}

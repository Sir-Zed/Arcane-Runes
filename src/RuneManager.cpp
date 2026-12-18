#include "RuneManager.h"

#include <numbers>

namespace ArcaneRunes
{
	namespace
	{
		constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;

		RE::ShadowSceneNode* GetMainShadowSceneNode()
		{
			auto& state = RE::BSShaderManager::State::GetSingleton();
			return state.shadowSceneNode[0];
		}

		RE::NiPoint3 Cross(const RE::NiPoint3& a, const RE::NiPoint3& b) noexcept
		{
			return {
				a.y * b.z - a.z * b.y,
				a.z * b.x - a.x * b.z,
				a.x * b.y - a.y * b.x
			};
		}

		RE::NiPoint3 Normalize(const RE::NiPoint3& v) noexcept
		{
			const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
			if (lenSq < 1e-6f) {
				return { 0.0f, 1.0f, 0.0f };
			}
			const float inv = 1.0f / std::sqrt(lenSq);
			return { v.x * inv, v.y * inv, v.z * inv };
		}

		RE::NiMatrix3 MakeRotationFromForwardZ(const RE::NiPoint3& a_forward) noexcept
		{
			const RE::NiPoint3 fwd = Normalize(a_forward);
			RE::NiPoint3 worldUp{ 0.0f, 0.0f, 1.0f };
			if (std::abs(fwd.z) > 0.96f) {
				worldUp = { 0.0f, 1.0f, 0.0f };
			}
			// Right-handed basis: col0 = -right, col1 = up, col2 = fwd => (-right) x up = fwd
			const RE::NiPoint3 right = Normalize(Cross(fwd, worldUp));
			const RE::NiPoint3 negRight{ -right.x, -right.y, -right.z };
			const RE::NiPoint3 up = Normalize(Cross(right, fwd));
			return RE::NiMatrix3(negRight, up, fwd).Transpose();
		}

		void ComputeActorAimVectors(RE::Actor* a_actor, bool a_useThirdPersonCamAim, RE::NiPoint3& a_outFwd, RE::NiPoint3& a_outRight, RE::NiPoint3& a_outUp) noexcept
		{
			bool gotFwd = false;
			if (a_useThirdPersonCamAim) {
				if (auto* cam = RE::PlayerCamera::GetSingleton(); cam && cam->IsInThirdPerson() && cam->cameraRoot) {
					a_outFwd = Normalize(cam->cameraRoot->world.rotate.GetVectorY());
					gotFwd = true;
				}
			}
			if (!gotFwd) {
				const float yaw = a_actor ? a_actor->GetAngleZ() : 0.0f;
				const float pitch = a_actor ? a_actor->GetAngleX() : 0.0f;
				a_outFwd = Normalize({
					std::sin(yaw) * std::cos(pitch),
					std::cos(yaw) * std::cos(pitch),
					-std::sin(pitch)
				});
			}
			RE::NiPoint3 worldUp{ 0.0f, 0.0f, 1.0f };
			if (std::abs(a_outFwd.z) > 0.96f) {
				worldUp = { 0.0f, 1.0f, 0.0f };
			}
			a_outRight = Normalize(Cross(a_outFwd, worldUp));
			a_outUp = Normalize(Cross(a_outRight, a_outFwd));
		}

		bool IsBlockingMenuOpen()
		{
			auto* ui = RE::UI::GetSingleton();
			if (!ui) {
				return true;
			}
			static constexpr std::array<const char*, 5> kBlockingMenus = {
				"Main Menu",
				"Loading Menu",
				"RaceSex Menu",
				"Mist Menu",
				"Fader Menu"
			};
			for (const auto* name : kBlockingMenus) {
				if (ui->IsMenuOpen(name)) {
					return true;
				}
			}
			return false;
		}

		bool IsDialogueOrUtilityMenuOpen()
		{
			auto* ui = RE::UI::GetSingleton();
			if (!ui) {
				return false;
			}
			static constexpr std::array<const char*, 7> kHideMenus = {
				"Dialogue Menu",
				"BarterMenu",
				"ContainerMenu",
				"InventoryMenu",
				"MagicMenu",
				"MapMenu",
				"Lockpicking Menu"
			};
			for (const auto* name : kHideMenus) {
				if (ui->IsMenuOpen(name)) {
					return true;
				}
			}
			return false;
		}

		bool IsFilteredOutForPlayer(RE::Actor* a_actor, const Settings& a_cfg)
		{
			if (!a_actor) {
				return true;
			}
			if (a_cfg.hideWhenSneaking && a_actor->IsSneaking()) return true;
			if (a_cfg.onlyInCombat && !a_actor->IsInCombat()) return true;
			if (a_cfg.hideWhileMounted && a_actor->IsOnMount()) return true;
			if (a_cfg.hideInDialogue && IsDialogueOrUtilityMenuOpen()) return true;
			if (a_cfg.hideWhileSprinting) {
				if (const auto* as = a_actor->AsActorState(); as && as->IsSprinting()) {
					return true;
				}
			}
			return false;
		}

		bool IsCasterActivelyCasting(RE::MagicCaster::State a_state) noexcept
		{
			using S = RE::MagicCaster::State;
			switch (a_state) {
			case S::kUnk01:
			case S::kUnk02:
			case S::kReady: // Spell fully charged & held cocked waiting to fire (e.g. holding Bolt)
			case S::kUnk04:
			case S::kCharging:
			case S::kCasting:
			case S::kUnk07:
				return true;
			default:
				return false;
			}
		}

		RE::NiNode* FindHandAttachNode(RE::NiAVObject* a_root3D, std::uint8_t a_hand, bool a_preferHandBone, std::string& a_outName)
		{
			if (!a_root3D) {
				return nullptr;
			}

			const std::array<const char*, 2> candidates = (a_hand == 0)
				? (a_preferHandBone
					? std::array<const char*, 2>{ "NPC L Hand [LHnd]", "NPC L MagicNode [LMag]" }
					: std::array<const char*, 2>{ "NPC L MagicNode [LMag]", "NPC L Hand [LHnd]" })
				: (a_preferHandBone
					? std::array<const char*, 2>{ "NPC R Hand [RHnd]", "NPC R MagicNode [RMag]" }
					: std::array<const char*, 2>{ "NPC R MagicNode [RMag]", "NPC R Hand [RHnd]" });

			for (const char* name : candidates) {
				if (auto* obj = a_root3D->GetObjectByName(name)) {
					if (auto* node = obj->AsNode()) {
						a_outName = name;
						return node;
					}
				}
			}
			a_outName = "Missing";
			return nullptr;
		}

		template <class Fn>
		void VisitGeometries(RE::NiAVObject* a_obj, Fn&& a_fn)
		{
			if (!a_obj) {
				return;
			}
			if (auto* geom = a_obj->AsGeometry()) {
				a_fn(geom);
			}
			if (auto* node = a_obj->AsNode()) {
				for (auto& child : node->GetChildren()) {
					if (child) {
						VisitGeometries(child.get(), a_fn);
					}
				}
			}
		}

		const char* GetStyleSuffix(int a_style) noexcept
		{
			switch (a_style) {
			case 1:
				return "_astral";
			case 2:
				return "_minimal";
			default:
				return "";
			}
		}

		std::string BuildMeshPath(RuneSchool a_school, bool a_isOuter, int a_style, bool a_useTint)
		{
			return std::string("meshes\\ArcaneRunes\\rune_") +
				GetSchoolName(a_school) +
				(a_isOuter ? "_outer" : "_inner") +
				GetStyleSuffix(a_style) +
				(a_useTint ? "_tint.nif" : ".nif");
		}

		std::string BuildParticlePath(RuneSchool a_school, bool a_useTint)
		{
			return std::string("meshes\\ArcaneRunes\\particle_") +
				GetSchoolName(a_school) +
				(a_useTint ? "_tint.nif" : ".nif");
		}
	}

	RE::NiPointer<RE::NiNode> RuneManager::LoadTemplateParticle(RuneSchool a_school, bool a_useTint)
	{
		const auto path = BuildParticlePath(a_school, a_useTint);
		if (auto it = meshCache_.find(path); it != meshCache_.end()) {
			return it->second;
		}
		if (failedMeshPaths_.contains(path)) {
			return nullptr;
		}

		RE::NiPointer<RE::NiNode> loaded;
		RE::BSModelDB::DBTraits::ArgsType args{};
		const auto err = RE::BSModelDB::Demand(path.c_str(), loaded, args);
		if (err != RE::BSResource::ErrorCode::kNone || !loaded) {
			spdlog::error("BSModelDB::Demand failed for particle '{}' (code {})", path, static_cast<int>(err));
			failedMeshPaths_[path] = true;
			std::scoped_lock lk(telemetryMutex_);
			telemetry_.failedMeshes = failedMeshPaths_.size();
			return nullptr;
		}

		ApplySchoolMaterial(loaded.get(), a_school, 2);
		meshCache_[path] = loaded;
		return loaded;
	}

	RE::NiPointer<RE::NiNode> RuneManager::LoadTemplateMesh(RuneSchool a_school, bool a_isOuter, int a_style, bool a_useTint)
	{
		const auto path = BuildMeshPath(a_school, a_isOuter, a_style, a_useTint);
		if (auto it = meshCache_.find(path); it != meshCache_.end()) {
			return it->second;
		}
		if (failedMeshPaths_.contains(path)) {
			return nullptr;
		}

		RE::NiPointer<RE::NiNode> loaded;
		RE::BSModelDB::DBTraits::ArgsType args{};
		const auto err = RE::BSModelDB::Demand(path.c_str(), loaded, args);
		if (err != RE::BSResource::ErrorCode::kNone || !loaded) {
			spdlog::error("BSModelDB::Demand failed for '{}' (code {})", path, static_cast<int>(err));
			failedMeshPaths_[path] = true;
			std::scoped_lock lk(telemetryMutex_);
			telemetry_.failedMeshes = failedMeshPaths_.size();
			telemetry_.lastError = "Missing or invalid mesh: " + path;
			return nullptr;
		}

		ApplySchoolMaterial(loaded.get(), a_school, a_isOuter ? 0 : 1);
		meshCache_[path] = loaded;
		spdlog::debug("Loaded rune template mesh '{}'", path);
		return loaded;
	}

	void RuneManager::MakeUniqueMaterials(RE::NiNode* a_node) const
	{
		if (!a_node) {
			return;
		}
		VisitGeometries(a_node, [](RE::BSGeometry* a_geom) {
			auto* shaderProp = a_geom->GetGeometryRuntimeData().shaderProperty.get();
			if (!shaderProp || shaderProp->GetMaterialType() != RE::BSShaderMaterial::Type::kEffect) {
				return;
			}
			auto* effectProp = static_cast<RE::BSEffectShaderProperty*>(shaderProp);
			if (auto* mat = effectProp->GetMaterial()) {
				if (auto* clonedMat = mat->Create()) {
					clonedMat->CopyMembers(mat);
					effectProp->SetMaterial(clonedMat, true);
				}
			}
		});
	}

	void RuneManager::ApplySchoolMaterial(RE::NiNode* a_node, RuneSchool a_school, int a_layerKind, float a_alphaMult) const
	{
		if (!a_node) {
			return;
		}
		const auto& cfg = Config::GetSingleton().Get();
		const auto& sv = cfg.schools[static_cast<std::size_t>(a_school)];
		const auto& col = (a_layerKind == 1 && cfg.separateLayerColors) ? sv.innerTint : sv.tint;

		VisitGeometries(a_node, [&](RE::BSGeometry* a_geom) {
			auto* shaderProp = a_geom->GetGeometryRuntimeData().shaderProperty.get();
			if (!shaderProp || shaderProp->GetMaterialType() != RE::BSShaderMaterial::Type::kEffect) {
				return;
			}
			auto* effectProp = static_cast<RE::BSEffectShaderProperty*>(shaderProp);
			auto* mat = effectProp->GetMaterial();
			if (!mat) {
				return;
			}

			if (cfg.useCustomTint) {
				mat->baseColor.red = col[0];
				mat->baseColor.green = col[1];
				mat->baseColor.blue = col[2];
			} else {
				mat->baseColor.red = 1.0f;
				mat->baseColor.green = 1.0f;
				mat->baseColor.blue = 1.0f;
			}
			mat->baseColor.alpha = std::clamp(cfg.opacity * a_alphaMult, 0.05f, 1.0f);
			const float baseGlow = (a_layerKind == 2) ? cfg.particleGlow : cfg.glowIntensity;
			mat->baseColorScale = std::clamp(baseGlow * sv.glowMult, 0.1f, 8.0f);
		});
	}

	void RuneManager::ApplyMaterialSettingsToAll()
	{
		for (auto& [path, node] : meshCache_) {
			if (!node) continue;
			const int layerKind = (path.find("particle_") != std::string::npos) ? 2 : ((path.find("_inner") != std::string::npos) ? 1 : 0);
			for (std::size_t i = 0; i < static_cast<std::size_t>(RuneSchool::kCount); ++i) {
				const auto school = static_cast<RuneSchool>(i);
				const std::string token = std::string("_") + GetSchoolName(school);
				if (path.find(token + "_") != std::string::npos || path.find(token + ".") != std::string::npos) {
					ApplySchoolMaterial(node.get(), school, layerKind);
					break;
				}
			}
		}
		for (auto& [key, rune] : activeRunes_) {
			if (rune.outerNode) ApplySchoolMaterial(rune.outerNode.get(), rune.school, 0, rune.lastAlphaMult);
			if (rune.innerNode) ApplySchoolMaterial(rune.innerNode.get(), rune.school, 1, rune.lastAlphaMult);
			for (auto& ps : rune.particles) {
				if (ps.node) {
					ApplySchoolMaterial(ps.node.get(), rune.school, 2);
				}
			}
		}
	}

	void RuneManager::ClearParticles(ActiveRune& a_rune)
	{
		for (auto& ps : a_rune.particles) {
			if (ps.node) {
				if (auto* p = ps.node->parent) {
					p->DetachChild(ps.node.get());
				}
				ps.node.reset();
			}
		}
		a_rune.particles.clear();
	}

	void RuneManager::DetachRune(ActiveRune& a_rune)
	{
		ClearParticles(a_rune);
		if (a_rune.pointLight) {
			if (auto* ssn = GetMainShadowSceneNode()) {
				ssn->RemoveLight(a_rune.pointLight.get());
			}
			if (auto* lp = a_rune.pointLight->parent) {
				lp->DetachChild(a_rune.pointLight.get());
			}
			a_rune.pointLight.reset();
		}
		if (a_rune.containerNode) {
			if (auto* parent = a_rune.containerNode->parent) {
				parent->DetachChild(a_rune.containerNode.get());
			}
		}
		a_rune.containerNode.reset();
		a_rune.outerNode.reset();
		a_rune.innerNode.reset();
		a_rune.attachedRoot3D = nullptr;
		a_rune.attachedParentNode = nullptr;
		a_rune.hasSmoothTransform = false;
		a_rune.poseHoldTimer = 0.0f;
	}

	bool RuneManager::AttachRune(ActiveRune& a_rune, RE::NiAVObject* a_root3D, std::uint8_t a_hand, RuneSchool a_school)
	{
		DetachRune(a_rune);

		const auto& cfg = Config::GetSingleton().Get();
		std::string attachName;
		RE::NiNode* handNode = nullptr;
		if (a_hand == 2) {
			attachName = a_root3D ? a_root3D->name.c_str() : "Root3D";
			handNode = a_root3D ? a_root3D->AsNode() : nullptr;
		} else {
			handNode = FindHandAttachNode(a_root3D, a_hand, cfg.attachToHandBone, attachName);
		}
		if (!handNode) {
			return false;
		}

		auto outerTmpl = LoadTemplateMesh(a_school, true, cfg.runeStyle, cfg.useCustomTint);
		auto innerTmpl = LoadTemplateMesh(a_school, false, cfg.runeStyle, cfg.useCustomTint);
		if (!outerTmpl || !innerTmpl) {
			return false;
		}

		auto* outerCloneObj = outerTmpl->Clone();
		auto* innerCloneObj = innerTmpl->Clone();
		if (!outerCloneObj || !innerCloneObj) {
			return false;
		}

		auto* outerNode = outerCloneObj->AsNode();
		auto* innerNode = innerCloneObj->AsNode();
		if (!outerNode || !innerNode) {
			return false;
		}

		auto* rootNode = RE::NiNode::Create(2);
		if (!rootNode) {
			return false;
		}

		rootNode->name = (a_hand == 2) ? "ArcaneRunes_Ground" : ((a_hand == 0) ? "ArcaneRunes_L" : "ArcaneRunes_R");
		rootNode->local.scale = 0.01f;
		rootNode->AttachChild(outerNode, true);
		rootNode->AttachChild(innerNode, true);

		MakeUniqueMaterials(outerNode);
		MakeUniqueMaterials(innerNode);
		ApplySchoolMaterial(outerNode, a_school, 0, a_rune.lastAlphaMult);
		ApplySchoolMaterial(innerNode, a_school, 1, a_rune.lastAlphaMult);

		handNode->AttachChild(rootNode, true);

		a_rune.containerNode.reset(rootNode);
		a_rune.outerNode.reset(outerNode);
		a_rune.innerNode.reset(innerNode);
		a_rune.attachedRoot3D = a_root3D;
		a_rune.attachedParentNode = handNode;
		a_rune.school = a_school;
		a_rune.attachedToHandBone = cfg.attachToHandBone;
		a_rune.usingTintMesh = cfg.useCustomTint;
		a_rune.runeStyle = cfg.runeStyle;
		a_rune.hand = a_hand;

		RE::NiUpdateData upd{};
		rootNode->Update(upd);

		spdlog::debug("Attached {} rune ({}) to {} on actor {:08X}",
			GetSchoolName(a_school),
			(a_hand == 0 ? "L" : "R"),
			attachName,
			a_rune.actorHandle.get() ? a_rune.actorHandle.get()->GetFormID() : 0);

		return true;
	}

	void RuneManager::StepRuneTransform(ActiveRune& a_rune, float a_delta)
	{
		if (!a_rune.containerNode || !a_rune.outerNode || !a_rune.innerNode) {
			return;
		}

		const auto& cfg = Config::GetSingleton().Get();
		const auto& sv = cfg.schools[static_cast<std::size_t>(a_rune.school)];

		const float targetAlpha = a_rune.wantVisible ? 1.0f : 0.0f;
		const float step = std::min(1.0f, cfg.fadeSpeed * a_delta);
		a_rune.fadeAlpha += (targetAlpha - a_rune.fadeAlpha) * step;

		if (!a_rune.wantVisible && a_rune.fadeAlpha < 0.03f) {
			a_rune.fadeAlpha = 0.0f;
			DetachRune(a_rune);
			return;
		}

		float spinMult = a_rune.isActivelyCasting ? cfg.castSpinBoost : 1.0f;
		if (a_rune.hand == 2) {
			spinMult *= cfg.groundCircleSpinMult;
		}
		a_rune.outerAngleRad += cfg.outerSpinDegPerSec * kDegToRad * spinMult * a_delta;
		a_rune.innerAngleRad += cfg.innerSpinDegPerSec * kDegToRad * spinMult * a_delta;
		a_rune.pulsePhase += cfg.pulseSpeed * a_delta;

		const float twoPi = std::numbers::pi_v<float> * 2.0f;
		if (a_rune.outerAngleRad > twoPi) a_rune.outerAngleRad -= twoPi;
		if (a_rune.outerAngleRad < -twoPi) a_rune.outerAngleRad += twoPi;
		if (a_rune.innerAngleRad > twoPi) a_rune.innerAngleRad -= twoPi;
		if (a_rune.innerAngleRad < -twoPi) a_rune.innerAngleRad += twoPi;
		if (a_rune.pulsePhase > twoPi) a_rune.pulsePhase -= twoPi;

		// Per-instance 1P crosshair opacity fade while actively casting hand runes
		const float desiredAlphaMult = (a_rune.isPlayer && a_rune.isFirstPerson && a_rune.isActivelyCasting && a_rune.hand != 2)
			? std::clamp(cfg.firstPersonCrosshairFade, 0.10f, 1.0f)
			: 1.0f;
		if (std::abs(a_rune.lastAlphaMult - desiredAlphaMult) > 0.01f) {
			a_rune.lastAlphaMult = desiredAlphaMult;
			ApplySchoolMaterial(a_rune.outerNode.get(), a_rune.school, 0, desiredAlphaMult);
			ApplySchoolMaterial(a_rune.innerNode.get(), a_rune.school, 1, desiredAlphaMult);
		}

		float baseScale = cfg.npcScale;
		if (a_rune.hand == 2) {
			baseScale = cfg.groundCircleScale * sv.scaleMult;
		} else {
			if (a_rune.isPlayer) {
				baseScale = a_rune.isFirstPerson ? cfg.firstPersonScale : cfg.thirdPersonScale;
			}
			if (a_rune.isDualCast) {
				baseScale *= cfg.dualCastScaleMult;
			}
			baseScale *= sv.scaleMult * a_rune.targetScale;
		}

		const float pulse = 1.0f + std::sin(a_rune.pulsePhase) * cfg.pulseAmount;
		const float easedScale = std::max(0.01f, baseScale * pulse * a_rune.fadeAlpha);

		auto actorPtr = a_rune.actorHandle.get();
		RE::Actor* actor = actorPtr ? actorPtr->As<RE::Actor>() : nullptr;
		RE::NiPoint3 pos{ 0.0f, 0.0f, 0.0f };
		RE::NiMatrix3 targetRot;
		bool hasTargetRot = false;

		if (a_rune.hand == 2 && actor && a_rune.attachedParentNode) {
			// Ground Master Circle: project flat horizontally right below the caster's feet
			const RE::NiPoint3 actorPos = actor->GetPosition();
			const RE::NiPoint3 groundTarget{ actorPos.x, actorPos.y, actorPos.z + cfg.groundCircleHeightOffset };
			const float pScale = std::max(0.001f, a_rune.attachedParentNode->world.scale);
			const RE::NiPoint3 worldDelta{
				(groundTarget.x - a_rune.attachedParentNode->world.translate.x) / pScale,
				(groundTarget.y - a_rune.attachedParentNode->world.translate.y) / pScale,
				(groundTarget.z - a_rune.attachedParentNode->world.translate.z) / pScale
			};
			pos = a_rune.attachedParentNode->world.rotate.Transpose() * worldDelta;
			targetRot = a_rune.attachedParentNode->world.rotate.Transpose();
			hasTargetRot = true;
		} else {
			const auto& baseOff = (a_rune.isPlayer && a_rune.isFirstPerson)
				? ((a_rune.hand == 0) ? cfg.leftFirstPersonOffset : cfg.firstPersonOffset)
				: ((a_rune.hand == 0) ? cfg.leftThirdPersonOffset : cfg.thirdPersonOffset);
			pos = { baseOff[0], baseOff[1], baseOff[2] };

			const bool useCamAim = a_rune.isPlayer && !a_rune.isFirstPerson && cfg.useCameraAimInThirdPerson && cfg.livePreviewMode == 0;
			RE::NiPoint3 aimFwd{ 0.0f, 1.0f, 0.0f };
			RE::NiPoint3 aimRight{ 1.0f, 0.0f, 0.0f };
			RE::NiPoint3 aimUp{ 0.0f, 0.0f, 1.0f };
			ComputeActorAimVectors(actor, useCamAim, aimFwd, aimRight, aimUp);

			const bool useDualCenter = a_rune.isDualCast && !(cfg.followPalmOnSelfAndBanish && a_rune.isPalmPoseCast);
			if (useDualCenter && a_rune.attachedRoot3D && a_rune.attachedParentNode) {
				std::string tmpName;
				auto* leftBone = FindHandAttachNode(a_rune.attachedRoot3D, 0, cfg.attachToHandBone, tmpName);
				auto* rightBone = FindHandAttachNode(a_rune.attachedRoot3D, 1, cfg.attachToHandBone, tmpName);
				const RE::NiPoint3 worldMid = (leftBone && rightBone)
					? RE::NiPoint3{
						(leftBone->world.translate.x + rightBone->world.translate.x) * 0.5f,
						(leftBone->world.translate.y + rightBone->world.translate.y) * 0.5f,
						(leftBone->world.translate.z + rightBone->world.translate.z) * 0.5f
					}
					: a_rune.attachedParentNode->world.translate;

				const RE::NiPoint3 worldTarget{
					worldMid.x + aimRight.x * cfg.dualCastOffset[0] + aimFwd.x * cfg.dualCastOffset[1] + aimUp.x * cfg.dualCastOffset[2],
					worldMid.y + aimRight.y * cfg.dualCastOffset[0] + aimFwd.y * cfg.dualCastOffset[1] + aimUp.y * cfg.dualCastOffset[2],
					worldMid.z + aimRight.z * cfg.dualCastOffset[0] + aimFwd.z * cfg.dualCastOffset[1] + aimUp.z * cfg.dualCastOffset[2]
				};
				const float pScale = std::max(0.001f, a_rune.attachedParentNode->world.scale);
				const RE::NiPoint3 worldDelta{
					(worldTarget.x - a_rune.attachedParentNode->world.translate.x) / pScale,
					(worldTarget.y - a_rune.attachedParentNode->world.translate.y) / pScale,
					(worldTarget.z - a_rune.attachedParentNode->world.translate.z) / pScale
				};
				pos = a_rune.attachedParentNode->world.rotate.Transpose() * worldDelta;

				const RE::NiMatrix3 desiredWorld = MakeRotationFromForwardZ(aimFwd);
				targetRot = a_rune.attachedParentNode->world.rotate.Transpose() * desiredWorld;
				hasTargetRot = true;
			} else if (a_rune.isPlayer && a_rune.isActivelyCasting) {
				if (cfg.followPalmOnSelfAndBanish && a_rune.isPalmPoseCast) {
					// Keep the rune locked to the hand bone's palm orientation/position instead of
					// forcing forward aim, since self-targeted/turn/banish animations rotate the palm
					// inward toward the chest or player.
					const float outSign = (a_rune.hand == 0) ? -1.0f : 1.0f;
					pos.x += outSign * cfg.selfCastOffset[0];
					pos.y += cfg.selfCastOffset[1];
					pos.z += cfg.selfCastOffset[2];
				} else if (cfg.faceAimWhileCasting && a_rune.attachedParentNode) {
					const float outSign = (a_rune.hand == 0) ? -1.0f : 1.0f;
					const float pScale = std::max(0.001f, a_rune.attachedParentNode->world.scale);
					const RE::NiPoint3 worldDelta{
						(aimRight.x * (outSign * cfg.castingOffset[0]) + aimFwd.x * cfg.castingOffset[1] + aimUp.x * cfg.castingOffset[2]) / pScale,
						(aimRight.y * (outSign * cfg.castingOffset[0]) + aimFwd.y * cfg.castingOffset[1] + aimUp.y * cfg.castingOffset[2]) / pScale,
						(aimRight.z * (outSign * cfg.castingOffset[0]) + aimFwd.z * cfg.castingOffset[1] + aimUp.z * cfg.castingOffset[2]) / pScale
					};
					const RE::NiPoint3 localDelta = a_rune.attachedParentNode->world.rotate.Transpose() * worldDelta;
					pos.x += localDelta.x;
					pos.y += localDelta.y;
					pos.z += localDelta.z;

					const RE::NiMatrix3 desiredWorld = MakeRotationFromForwardZ(aimFwd);
					targetRot = a_rune.attachedParentNode->world.rotate.Transpose() * desiredWorld;
					hasTargetRot = true;
				} else {
					pos.x += cfg.castingOffset[0];
					pos.y += cfg.castingOffset[1];
					pos.z += cfg.castingOffset[2];
				}
			}
		}

		if (!hasTargetRot) {
			const auto& euler = (a_rune.isPlayer && !a_rune.isFirstPerson)
				? ((a_rune.hand == 0) ? cfg.leftThirdPersonRotationEulerDeg : cfg.thirdPersonRotationEulerDeg)
				: ((a_rune.hand == 0) ? cfg.leftFirstPersonRotationEulerDeg : cfg.rotationEulerDeg);
			targetRot.SetEulerAnglesXYZ(
				euler[0] * kDegToRad,
				euler[1] * kDegToRad,
				euler[2] * kDegToRad);
		}

		// Purely visual smooth glide & quaternion rotation transition (zero gameplay casting delay)
		if (!a_rune.hasSmoothTransform || a_delta <= 0.0f || cfg.transformBlendSpeed >= 39.5f) {
			a_rune.smoothPos = pos;
			a_rune.smoothRot = RE::NiQuaternion(targetRot);
			a_rune.smoothScale = easedScale;
			a_rune.hasSmoothTransform = true;
		} else {
			const float blendAlpha = 1.0f - std::exp(-std::max(1.0f, cfg.transformBlendSpeed) * a_delta);
			a_rune.smoothPos.x += (pos.x - a_rune.smoothPos.x) * blendAlpha;
			a_rune.smoothPos.y += (pos.y - a_rune.smoothPos.y) * blendAlpha;
			a_rune.smoothPos.z += (pos.z - a_rune.smoothPos.z) * blendAlpha;
			a_rune.smoothScale += (easedScale - a_rune.smoothScale) * blendAlpha;

			RE::NiQuaternion qT(targetRot);
			if (a_rune.smoothRot.Dot(qT) < 0.0f) {
				qT.Neg();
			}
			a_rune.smoothRot.w += (qT.w - a_rune.smoothRot.w) * blendAlpha;
			a_rune.smoothRot.x += (qT.x - a_rune.smoothRot.x) * blendAlpha;
			a_rune.smoothRot.y += (qT.y - a_rune.smoothRot.y) * blendAlpha;
			a_rune.smoothRot.z += (qT.z - a_rune.smoothRot.z) * blendAlpha;
			const float qLen = std::sqrt(
				a_rune.smoothRot.w * a_rune.smoothRot.w +
				a_rune.smoothRot.x * a_rune.smoothRot.x +
				a_rune.smoothRot.y * a_rune.smoothRot.y +
				a_rune.smoothRot.z * a_rune.smoothRot.z);
			if (qLen > 1e-5f) {
				const float inv = 1.0f / qLen;
				a_rune.smoothRot.w *= inv;
				a_rune.smoothRot.x *= inv;
				a_rune.smoothRot.y *= inv;
				a_rune.smoothRot.z *= inv;
			}
		}

		pos = a_rune.smoothPos;
		a_rune.containerNode->local.translate = pos;
		a_rune.containerNode->local.rotate = a_rune.smoothRot.ToRotation();
		a_rune.containerNode->local.scale = a_rune.smoothScale;

		// Sync real-time ENB/world point light on player rune
		if (a_rune.isPlayer) {
			if (cfg.enablePointLight) {
				if (!a_rune.pointLight) {
					if (auto* light = RE::NiPointLight::Create()) {
						light->name = "ArcaneRune_PointLight";
						light->SetLightAttenuation(std::max(30.0f, cfg.pointLightRadius));
						light->local.translate = RE::NiPoint3{ 0.0f, 0.0f, 4.0f };
						a_rune.containerNode->AttachChild(light, true);
						if (auto* ssn = GetMainShadowSceneNode()) {
							ssn->AddLight(light);
						}
						a_rune.pointLight.reset(light);
					}
				}
				if (a_rune.pointLight) {
					auto& ld = a_rune.pointLight->GetLightRuntimeData();
					ld.diffuse = RE::NiColor{ sv.tint[0], sv.tint[1], sv.tint[2] };
					ld.ambient = RE::NiColor{ 0.0f, 0.0f, 0.0f };
					const float boost = a_rune.isActivelyCasting ? cfg.pointLightCastBoost : 1.0f;
					ld.fade = std::max(0.0f, cfg.pointLightIntensity * a_rune.fadeAlpha * boost * (1.0f + std::sin(a_rune.pulsePhase) * 0.12f));
					a_rune.pointLight->SetLightAttenuation(std::max(30.0f, cfg.pointLightRadius));
				}
			} else if (a_rune.pointLight) {
				if (auto* ssn = GetMainShadowSceneNode()) {
					ssn->RemoveLight(a_rune.pointLight.get());
				}
				a_rune.containerNode->DetachChild(a_rune.pointLight.get());
				a_rune.pointLight.reset();
			}
		}

		a_rune.outerNode->local.translate = RE::NiPoint3{ 0.0f, 0.0f, 0.0f };
		a_rune.outerNode->local.rotate.MakeZRotation(a_rune.outerAngleRad);

		a_rune.innerNode->local.translate = RE::NiPoint3{ 0.0f, 0.0f, cfg.layerGap };
		a_rune.innerNode->local.rotate.MakeZRotation(a_rune.innerAngleRad);

		if (a_rune.attachedParentNode) {
			const RE::NiMatrix3 containerWorldRot = a_rune.attachedParentNode->world.rotate * a_rune.containerNode->local.rotate;
			const RE::NiPoint3 scaledLocal{
				pos.x * a_rune.attachedParentNode->world.scale,
				pos.y * a_rune.attachedParentNode->world.scale,
				pos.z * a_rune.attachedParentNode->world.scale
			};
			const RE::NiPoint3 containerWorldPos = a_rune.attachedParentNode->world.translate + (a_rune.attachedParentNode->world.rotate * scaledLocal);
			SyncParticles(a_rune, a_delta, containerWorldRot, containerWorldPos);
		}

		RE::NiUpdateData upd{};
		upd.time = a_delta;
		a_rune.containerNode->Update(upd);
	}

	void RuneManager::SyncParticles(
		ActiveRune&          a_rune,
		float                a_delta,
		const RE::NiMatrix3& a_containerWorldRot,
		const RE::NiPoint3&  a_containerWorldPos)
	{
		const auto& cfg = Config::GetSingleton().Get();
		if (!cfg.enableParticles || (!a_rune.isPlayer && !cfg.particlesOnNPCs) || !a_rune.containerNode) {
			ClearParticles(a_rune);
			return;
		}

		const int targetCount = a_rune.isPlayer
			? std::clamp(cfg.particleCount, 1, 24)
			: std::clamp(cfg.particleCount, 1, 6);

		if (static_cast<int>(a_rune.particles.size()) != targetCount) {
			ClearParticles(a_rune);
			auto tmpl = LoadTemplateParticle(a_rune.school, cfg.useCustomTint);
			if (!tmpl) {
				return;
			}

			a_rune.particles.reserve(static_cast<std::size_t>(targetCount));
			for (int i = 0; i < targetCount; ++i) {
				auto* cloneObj = tmpl->Clone();
				auto* pNode = cloneObj ? cloneObj->AsNode() : nullptr;
				if (!pNode) {
					continue;
				}
				pNode->name = "ArcaneRune_Particle";
				ApplySchoolMaterial(pNode, a_rune.school, 2);
				a_rune.containerNode->AttachChild(pNode, true);

				// Deterministic golden-ratio spread so particles never clump
				const float frac = static_cast<float>(i) / static_cast<float>(std::max(1, targetCount));
				const float h1 = std::fmod(static_cast<float>(i) * 0.6180339f + 0.13f, 1.0f);
				const float h2 = std::fmod(static_cast<float>(i) * 0.3819660f + 0.47f, 1.0f);

				ParticleSlot slot;
				slot.node.reset(pNode);
				slot.phase = frac;
				slot.speed = 0.45f + h1 * 0.55f;
				slot.radius = 4.5f + h2 * 8.5f;
				slot.angle = frac * std::numbers::pi_v<float> * 2.0f + h1 * 1.4f;
				slot.angularVel = (h2 > 0.5f ? 1.0f : -1.0f) * (0.8f + h1 * 1.6f);
				slot.sizeSeed = 0.65f + h2 * 0.70f;
				slot.spinAngle = h1 * 6.283f;
				slot.spinVel = (h1 > 0.5f ? 1.0f : -1.0f) * (1.5f + h2 * 3.0f);
				slot.jitterSeed = h1 * 37.0f + h2 * 13.0f;
				a_rune.particles.push_back(std::move(slot));
			}
		}

		// Compute camera-facing billboard basis + world-up expressed in containerNode local space
		const RE::NiPoint3 camPos = RE::PlayerCamera::GetActiveCameraPosition();
		const RE::NiPoint3 toCam = Normalize(RE::NiPoint3{
			camPos.x - a_containerWorldPos.x,
			camPos.y - a_containerWorldPos.y,
			camPos.z - a_containerWorldPos.z
		});
		const RE::NiMatrix3 containerInvRot = a_containerWorldRot.Transpose();
		const RE::NiMatrix3 billboardBaseLocal = containerInvRot * MakeRotationFromForwardZ(toCam);
		const RE::NiPoint3 worldUpLocal = containerInvRot * RE::NiPoint3{ 0.0f, 0.0f, 1.0f };

		const float speedMult = cfg.particleSpeed * (a_rune.isActivelyCasting ? cfg.particleCastBoost : 1.0f);
		const float pi = std::numbers::pi_v<float>;
		const float twoPi = pi * 2.0f;
		const float timeStep = (a_delta > 0.0f) ? a_delta : 0.0f;

		for (auto& p : a_rune.particles) {
			if (!p.node) continue;

			p.phase = std::fmod(p.phase + p.speed * speedMult * timeStep, 1.0f);
			if (p.phase < 0.0f) p.phase += 1.0f;

			p.angle += p.angularVel * speedMult * timeStep;
			if (p.angle > twoPi) p.angle -= twoPi;
			if (p.angle < -twoPi) p.angle += twoPi;

			p.spinAngle += p.spinVel * speedMult * timeStep;
			if (p.spinAngle > twoPi) p.spinAngle -= twoPi;
			if (p.spinAngle < -twoPi) p.spinAngle += twoPi;

			const float t = p.phase;
			float lifeEnv = std::sin(t * pi);
			lifeEnv = std::pow(std::max(0.0f, lifeEnv), 0.72f);

			RE::NiPoint3 lp{ 0.0f, 0.0f, 0.0f };
			float extraScale = 1.0f;

			switch (a_rune.school) {
			case RuneSchool::kFire:
			{
				// Swirling hot embers rising upward in world space
				const float r = p.radius * (0.75f + t * 0.45f);
				const float th = p.angle + t * 1.8f;
				const float rise = t * 13.0f;
				lp = {
					std::cos(th) * r + worldUpLocal.x * rise,
					std::sin(th) * r + worldUpLocal.y * rise,
					0.8f + t * 3.0f + worldUpLocal.z * rise
				};
				extraScale = 0.85f + 0.35f * std::sin(t * 18.0f + p.jitterSeed);
				break;
			}
			case RuneSchool::kFrost:
			{
				// Drifting crystalline flakes falling gently
				const float r = p.radius * (0.8f + t * 0.5f);
				const float drift = -t * 9.5f;
				lp = {
					std::cos(p.angle) * r + worldUpLocal.x * drift,
					std::sin(p.angle) * r + worldUpLocal.y * drift,
					0.8f + std::sin(t * pi) * 2.5f + worldUpLocal.z * drift
				};
				break;
			}
			case RuneSchool::kShock:
			{
				// Snapping electric arcs jumping between radial steps
				const float snap = std::floor(t * 6.0f) * 2.399f + p.jitterSeed;
				const float r = 4.0f + std::fmod(snap * 3.7f, 10.5f);
				lp = {
					std::cos(p.angle + snap) * r,
					std::sin(p.angle + snap) * r,
					0.8f + std::sin(snap * 1.7f) * 3.2f
				};
				extraScale = 0.65f + 0.65f * std::abs(std::sin(t * 28.0f + p.jitterSeed));
				break;
			}
			case RuneSchool::kRestoration:
			case RuneSchool::kSun:
			{
				// Ascending golden starlight motes
				const float r = p.radius * (1.0f - t * 0.25f);
				const float rise = t * 11.0f;
				lp = {
					std::cos(p.angle + t * 0.9f) * r + worldUpLocal.x * rise,
					std::sin(p.angle + t * 0.9f) * r + worldUpLocal.y * rise,
					1.0f + t * 4.0f + worldUpLocal.z * rise
				};
				extraScale = 0.8f + 0.3f * std::sin(t * 10.0f + p.jitterSeed);
				break;
			}
			case RuneSchool::kConjuration:
			{
				// Oblivion vortex spiraling INWARD toward portal center
				const float r = (13.5f - t * 11.5f) * (0.7f + 0.3f * p.sizeSeed);
				const float th = p.angle + t * 3.5f;
				lp = {
					std::cos(th) * r,
					std::sin(th) * r,
					0.5f + std::sin(t * pi) * 3.5f
				};
				break;
			}
			case RuneSchool::kNecromancy:
			{
				// Undulating ghostly soul wisps drifting upward
				const float r = p.radius + std::sin(t * twoPi + p.jitterSeed) * 2.2f;
				const float rise = t * 12.0f;
				lp = {
					std::cos(p.angle) * r + worldUpLocal.x * rise,
					std::sin(p.angle) * r + worldUpLocal.y * rise,
					0.8f + std::cos(t * pi) * 2.2f + worldUpLocal.z * rise
				};
				break;
			}
			case RuneSchool::kAlteration:
			{
				// Locked geometric mana diamonds orbiting perimeter
				const float r = 8.0f + 4.5f * p.sizeSeed;
				const float th = p.angle + t * 2.4f;
				lp = {
					std::cos(th) * r,
					std::sin(th) * r,
					1.2f + 2.2f * std::sin(th * 2.0f)
				};
				break;
			}
			case RuneSchool::kIllusion:
			{
				// Soft figure-8 / rose-curve dream motes
				const float r = 6.5f + 5.5f * std::sin(t * twoPi + p.jitterSeed);
				const float th = p.angle + std::sin(t * pi) * 1.2f;
				lp = {
					std::cos(th) * r,
					std::sin(th) * r,
					1.0f + std::cos(th * 3.0f) * 2.2f
				};
				break;
			}
			case RuneSchool::kPoison:
			{
				// Toxic bubbles swelling upward before popping
				const float r = p.radius * 0.85f;
				const float rise = t * 10.0f;
				lp = {
					std::cos(p.angle) * r + worldUpLocal.x * rise,
					std::sin(p.angle) * r + worldUpLocal.y * rise,
					0.6f + worldUpLocal.z * rise
				};
				extraScale = 0.6f + t * 0.85f;
				break;
			}
			case RuneSchool::kWard:
			{
				// Dome barrier shards shimmering across front hemisphere (+Z)
				const float r = 5.0f + 7.5f * std::sin(t * pi);
				lp = {
					std::cos(p.angle) * r,
					std::sin(p.angle) * r,
					1.5f + 4.5f * std::cos(t * pi * 0.5f)
				};
				break;
			}
			default: // Ritual / Master
			{
				// Energetic forward star burst
				const float r = 4.0f + t * 10.5f;
				const float th = p.angle + t * 2.2f;
				lp = {
					std::cos(th) * r,
					std::sin(th) * r,
					0.8f + t * 5.0f
				};
				break;
			}
			}

			p.node->local.translate = lp;
			p.node->local.scale = std::max(0.001f, cfg.particleScale * p.sizeSeed * extraScale * lifeEnv * a_rune.fadeAlpha);

			RE::NiMatrix3 zSpin;
			zSpin.MakeZRotation(p.spinAngle);
			p.node->local.rotate = billboardBaseLocal * zSpin;
		}
	}

	void RuneManager::UpdateHand(
		RE::Actor*                     a_actor,
		bool                           a_isPlayer,
		bool                           a_isFirstPerson,
		RE::NiAVObject*                a_root3D,
		std::uint8_t                   a_hand,
		RE::MagicSystem::CastingSource a_source,
		float                          a_delta)
	{
		const auto& cfg = Config::GetSingleton().Get();
		const ActorHandKey key{ a_actor->GetFormID(), a_hand };

		auto* caster = a_actor->GetMagicCaster(a_source);
		auto* otherCaster = a_actor->GetMagicCaster(
			a_hand == 0 ? RE::MagicSystem::CastingSource::kRightHand : RE::MagicSystem::CastingSource::kLeftHand);
		const auto state = caster ? caster->state.get() : RE::MagicCaster::State::kNone;
		const auto otherState = otherCaster ? otherCaster->state.get() : RE::MagicCaster::State::kNone;
		bool isDual = a_actor->IsDualCasting() ||
			(caster && caster->GetIsDualCasting()) ||
			(otherCaster && otherCaster->GetIsDualCasting());

		const RE::MagicItem* spell = caster ? caster->currentSpell : nullptr;
		if (!spell) {
			if (auto* equipped = a_actor->GetEquippedObject(a_hand == 0)) {
				spell = equipped->As<RE::MagicItem>();
			}
		}
		if (!spell && isDual && otherCaster) {
			spell = otherCaster->currentSpell;
			if (!spell) {
				if (auto* otherEq = a_actor->GetEquippedObject(a_hand != 0)) {
					spell = otherEq->As<RE::MagicItem>();
				}
			}
		}

		const auto* actorState = a_actor->AsActorState();
		const bool weaponDrawn = actorState ? actorState->IsWeaponDrawn() : false;
		bool activelyCasting = IsCasterActivelyCasting(state) || (isDual && IsCasterActivelyCasting(otherState));

		const bool previewing = a_isPlayer && (cfg.livePreviewMode != 0);
		if (previewing) {
			if (!spell) {
				if (auto* altEq = a_actor->GetEquippedObject(a_hand != 0)) {
					spell = altEq->As<RE::MagicItem>();
				}
			}
			isDual = (cfg.livePreviewMode == 3);
			activelyCasting = (cfg.livePreviewMode == 2 || cfg.livePreviewMode == 3);
		}

		SpellClassification cls;
		if (spell) {
			cls = SpellClassifier::Classify(spell, isDual);
		} else if (previewing) {
			cls.school = RuneSchool::kFire;
			cls.spellName = "Preview Rune";
			cls.tierScale = 1.0f;
		}
		if (previewing && (cfg.livePreviewMode == 2 || cfg.livePreviewMode == 3)) {
			// Single/Dual Cast live preview modes specifically test forward aim offsets even if Healing/Conjure is equipped
			cls.isPalmPoseCast = false;
		}

		const bool suppressDualCenter = cfg.followPalmOnSelfAndBanish && cls.isPalmPoseCast;
		bool allowHand = (a_hand == 0) ? cfg.showOnLeftHand : cfg.showOnRightHand;
		if (a_isPlayer) {
			if (a_isFirstPerson && !cfg.showInFirstPerson) allowHand = false;
			if (!a_isFirstPerson && !cfg.showInThirdPerson) allowHand = false;
			if (!previewing && IsFilteredOutForPlayer(a_actor, cfg)) allowHand = false;
		}
		if (isDual && !suppressDualCenter && a_hand == 0) {
			// On forward-aimed dual cast, project one unified centered rune between both hands instead of duplicating
			allowHand = false;
		}
		if (previewing && cfg.livePreviewMode == 4) {
			allowHand = false; // Master Ground Circle preview hides hand runes cleanly unless toggled
		}

		auto it = activeRunes_.find(key);
		float lingerLeft = (it != activeRunes_.end()) ? it->second.lingerTimer : 0.0f;
		float poseHoldLeft = (it != activeRunes_.end()) ? it->second.poseHoldTimer : 0.0f;
		if (activelyCasting) {
			lingerLeft = cfg.castLingerSeconds;
			poseHoldLeft = previewing ? 0.0f : cfg.castPoseHoldSeconds;
		} else {
			if (lingerLeft > 0.0f) {
				lingerLeft = std::max(0.0f, lingerLeft - a_delta);
			}
			if (poseHoldLeft > 0.0f) {
				poseHoldLeft = std::max(0.0f, poseHoldLeft - a_delta);
			}
		}
		const bool keepCastPose = activelyCasting || (poseHoldLeft > 0.0f);

		const bool readyDrawn = cfg.showWhileReady && weaponDrawn && (state == RE::MagicCaster::State::kNone);
		const bool wantShow = cfg.enabled &&
			allowHand &&
			a_root3D != nullptr &&
			!a_actor->IsDead() &&
			(previewing || (spell != nullptr && (keepCastPose || readyDrawn || lingerLeft > 0.0f)));

		if (wantShow) {
			if (it == activeRunes_.end()) {
				ActiveRune fresh;
				fresh.actorHandle = a_actor->GetHandle();
				it = activeRunes_.emplace(key, std::move(fresh)).first;
			}
			auto& rune = it->second;
			rune.isPlayer = a_isPlayer;
			rune.isFirstPerson = a_isFirstPerson;
			rune.isDualCast = isDual;
			rune.isActivelyCasting = keepCastPose;
			rune.isPalmPoseCast = cls.isPalmPoseCast;
			rune.lingerTimer = lingerLeft;
			rune.poseHoldTimer = poseHoldLeft;
			rune.wantVisible = true;
			rune.hand = a_hand;
			rune.targetScale = cfg.scaleBySpellTier ? cls.tierScale : 1.0f;
			if (previewing) {
				rune.fadeAlpha = 1.0f;
			}

			const bool needReattach = !rune.containerNode ||
				rune.attachedRoot3D != a_root3D ||
				rune.school != cls.school ||
				rune.attachedToHandBone != cfg.attachToHandBone ||
				rune.usingTintMesh != cfg.useCustomTint ||
				rune.runeStyle != cfg.runeStyle ||
				rune.containerNode->parent == nullptr;

			if (needReattach) {
				AttachRune(rune, a_root3D, a_hand, cls.school);
			}
		} else if (it != activeRunes_.end()) {
			it->second.wantVisible = false;
			it->second.isActivelyCasting = false;
			it->second.lingerTimer = 0.0f;
			it->second.poseHoldTimer = 0.0f;
		}

		if (a_isPlayer) {
			std::string nodeName = "None";
			if (a_root3D) {
				FindHandAttachNode(a_root3D, a_hand, cfg.attachToHandBone, nodeName);
			}
			std::scoped_lock lk(telemetryMutex_);
			auto& ht = (a_hand == 0) ? telemetry_.leftHand : telemetry_.rightHand;
			if (ht.casterState != static_cast<int>(state)) {
				spdlog::debug("Player {} hand state -> {} (spell='{}', drawn={})",
					(a_hand == 0 ? "L" : "R"),
					static_cast<int>(state),
					spell ? cls.spellName : "None",
					weaponDrawn);
			}
			ht.spellName = spell ? cls.spellName : "None";
			ht.school = cls.school;
			ht.casterState = static_cast<int>(state);
			ht.dualCast = isDual;
			ht.runeVisible = wantShow;
			ht.meshLoaded = !failedMeshPaths_.contains(BuildMeshPath(cls.school, true, cfg.runeStyle, cfg.useCustomTint));
			ht.attachNodeName = nodeName;
		}
	}

	void RuneManager::UpdateGroundCircle(RE::Actor* a_actor, bool a_isPlayer, bool a_isFirstPerson, RE::NiAVObject* a_root3D, float a_delta)
	{
		const auto& cfg = Config::GetSingleton().Get();
		const ActorHandKey key{ a_actor->GetFormID(), 2 };

		auto* lc = a_actor->GetMagicCaster(RE::MagicSystem::CastingSource::kLeftHand);
		auto* rc = a_actor->GetMagicCaster(RE::MagicSystem::CastingSource::kRightHand);

		const RE::MagicItem* twoHandSpell = nullptr;
		auto checkTwoHand = [&](RE::MagicCaster* a_c, bool a_isLeft) {
			if (twoHandSpell) return;
			const RE::MagicItem* sp = a_c ? a_c->currentSpell : nullptr;
			if (!sp) {
				if (auto* eq = a_actor->GetEquippedObject(a_isLeft)) {
					sp = eq->As<RE::MagicItem>();
				}
			}
			if (sp && sp->IsTwoHanded()) {
				twoHandSpell = sp;
			}
		};
		checkTwoHand(rc, false);
		checkTwoHand(lc, true);

		const auto ls = lc ? lc->state.get() : RE::MagicCaster::State::kNone;
		const auto rs = rc ? rc->state.get() : RE::MagicCaster::State::kNone;
		const bool activelyCasting = IsCasterActivelyCasting(ls) || IsCasterActivelyCasting(rs);
		const auto* actorState = a_actor->AsActorState();
		const bool weaponDrawn = actorState ? actorState->IsWeaponDrawn() : false;
		const bool previewing = a_isPlayer && (cfg.livePreviewMode == 4);

		auto it = activeRunes_.find(key);
		float lingerLeft = (it != activeRunes_.end()) ? it->second.lingerTimer : 0.0f;
		if (twoHandSpell && activelyCasting) {
			lingerLeft = cfg.castLingerSeconds;
		} else if (lingerLeft > 0.0f) {
			lingerLeft = std::max(0.0f, lingerLeft - a_delta);
		}

		bool allowGround = cfg.enabled && cfg.enableGroundCircle && a_root3D != nullptr && !a_actor->IsDead();
		if (a_isPlayer && !previewing && IsFilteredOutForPlayer(a_actor, cfg)) {
			allowGround = false;
		}
		const bool readyTwoHand = cfg.groundCircleWhileReady && weaponDrawn && (twoHandSpell != nullptr);
		const bool wantShow = allowGround && (previewing || (twoHandSpell != nullptr && (activelyCasting || readyTwoHand || lingerLeft > 0.0f)));

		SpellClassification cls;
		if (twoHandSpell) {
			cls = SpellClassifier::Classify(twoHandSpell, false);
		} else if (previewing) {
			// Try equipped spell for matching school, fallback to Ritual
			const RE::MagicItem* anyEq = nullptr;
			if (auto* eqR = a_actor->GetEquippedObject(false)) anyEq = eqR->As<RE::MagicItem>();
			if (!anyEq) {
				if (auto* eqL = a_actor->GetEquippedObject(true)) anyEq = eqL->As<RE::MagicItem>();
			}
			if (anyEq) {
				cls = SpellClassifier::Classify(anyEq, false);
			} else {
				cls.school = RuneSchool::kRitual;
				cls.spellName = "Preview Ground Circle";
			}
		}

		if (wantShow) {
			if (it == activeRunes_.end()) {
				ActiveRune fresh;
				fresh.actorHandle = a_actor->GetHandle();
				it = activeRunes_.emplace(key, std::move(fresh)).first;
			}
			auto& rune = it->second;
			rune.isPlayer = a_isPlayer;
			rune.isFirstPerson = a_isFirstPerson;
			rune.isDualCast = false;
			rune.isActivelyCasting = activelyCasting || previewing;
			rune.lingerTimer = lingerLeft;
			rune.wantVisible = true;
			rune.hand = 2;
			rune.targetScale = 1.0f;
			if (previewing) {
				rune.fadeAlpha = 1.0f;
			}

			const bool needReattach = !rune.containerNode ||
				rune.attachedRoot3D != a_root3D ||
				rune.school != cls.school ||
				rune.usingTintMesh != cfg.useCustomTint ||
				rune.runeStyle != cfg.runeStyle ||
				rune.containerNode->parent == nullptr;

			if (needReattach) {
				AttachRune(rune, a_root3D, 2, cls.school);
			}
		} else if (it != activeRunes_.end()) {
			it->second.wantVisible = false;
			it->second.isActivelyCasting = false;
			it->second.lingerTimer = 0.0f;
			it->second.poseHoldTimer = 0.0f;
		}
	}

	void RuneManager::UpdateActor(RE::Actor* a_actor, bool a_isPlayer, float a_delta)
	{
		if (!a_actor || !a_actor->Is3DLoaded()) {
			return;
		}

		bool isFirstPerson = false;
		RE::NiAVObject* root3D = nullptr;
		if (a_isPlayer) {
			if (auto* cam = RE::PlayerCamera::GetSingleton()) {
				isFirstPerson = cam->IsInFirstPerson();
			}
			root3D = a_actor->Get3D(isFirstPerson);
			std::scoped_lock lk(telemetryMutex_);
			telemetry_.inFirstPerson = isFirstPerson;
			telemetry_.has1P3D = (a_actor->Get3D(true) != nullptr);
			telemetry_.has3P3D = (a_actor->Get3D(false) != nullptr);
		} else {
			root3D = a_actor->Get3D(false);
		}

		UpdateHand(a_actor, a_isPlayer, isFirstPerson, root3D, 0, RE::MagicSystem::CastingSource::kLeftHand, a_delta);
		UpdateHand(a_actor, a_isPlayer, isFirstPerson, root3D, 1, RE::MagicSystem::CastingSource::kRightHand, a_delta);
		UpdateGroundCircle(a_actor, a_isPlayer, isFirstPerson, root3D, a_delta);
	}

	void RuneManager::Update(float a_delta)
	{
		if (IsBlockingMenuOpen()) {
			return;
		}

		auto* ui = RE::UI::GetSingleton();
		if (ui && ui->GameIsPaused()) {
			return;
		}

		const float dt = std::clamp(a_delta, 0.0001f, 0.05f);
		const auto& cfg = Config::GetSingleton().Get();

		auto* player = RE::PlayerCharacter::GetSingleton();
		if (player && cfg.showOnPlayer) {
			UpdateActor(player, true, dt);
		}

		if (cfg.showOnNPCs && player) {
			const auto playerPos = player->GetPosition();
			const float maxDistSq = cfg.maxNPCDistance * cfg.maxNPCDistance;

			if (auto* procLists = RE::ProcessLists::GetSingleton()) {
				for (auto& handle : procLists->highActorHandles) {
					auto actorPtr = handle.get();
					auto* actor = actorPtr.get();
					if (!actor || actor == player || actor->IsDead() || !actor->Is3DLoaded()) {
						continue;
					}
					if (playerPos.GetSquaredDistance(actor->GetPosition()) > maxDistSq) {
						continue;
					}
					// Skip actors with no spells equipped on either hand to keep per-frame cost near zero
					auto* lc = actor->GetMagicCaster(RE::MagicSystem::CastingSource::kLeftHand);
					auto* rc = actor->GetMagicCaster(RE::MagicSystem::CastingSource::kRightHand);
					const bool anySpell = (lc && lc->currentSpell) || (rc && rc->currentSpell);
					if (anySpell) {
						UpdateActor(actor, false, dt);
					}
				}
			}
		}

		// Step transforms and prune detached/unloaded entries
		for (auto it = activeRunes_.begin(); it != activeRunes_.end();) {
			auto& rune = it->second;
			auto actorPtr = rune.actorHandle.get();
			if (!actorPtr || actorPtr->IsDead() || !actorPtr->Is3DLoaded()) {
				DetachRune(rune);
				it = activeRunes_.erase(it);
				continue;
			}
			StepRuneTransform(rune, dt);
			if (!rune.containerNode && !rune.wantVisible) {
				it = activeRunes_.erase(it);
				continue;
			}
			++it;
		}

		std::scoped_lock lk(telemetryMutex_);
		telemetry_.activeRuneCount = activeRunes_.size();
		telemetry_.cachedMeshes = meshCache_.size();
		telemetry_.failedMeshes = failedMeshPaths_.size();
	}

	void RuneManager::RefreshLiveMenu()
	{
		if (IsBlockingMenuOpen()) {
			return;
		}
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !player->Is3DLoaded()) {
			return;
		}

		const auto& cfg = Config::GetSingleton().Get();
		if (cfg.showOnPlayer) {
			UpdateActor(player, true, 0.0f);
		}

		for (auto it = activeRunes_.begin(); it != activeRunes_.end();) {
			auto& rune = it->second;
			if (!rune.isPlayer) {
				++it;
				continue;
			}
			if (!rune.wantVisible) {
				DetachRune(rune);
				it = activeRunes_.erase(it);
				continue;
			}
			rune.fadeAlpha = 1.0f;
			StepRuneTransform(rune, 0.0f);
			++it;
		}

		std::scoped_lock lk(telemetryMutex_);
		telemetry_.activeRuneCount = activeRunes_.size();
		telemetry_.cachedMeshes = meshCache_.size();
		telemetry_.failedMeshes = failedMeshPaths_.size();
	}

	void RuneManager::ResetAll()
	{
		for (auto& [key, rune] : activeRunes_) {
			DetachRune(rune);
		}
		activeRunes_.clear();
		spdlog::info("Reset all active rune instances.");
	}

	DebugTelemetry RuneManager::GetTelemetry() const
	{
		std::scoped_lock lk(telemetryMutex_);
		return telemetry_;
	}
}

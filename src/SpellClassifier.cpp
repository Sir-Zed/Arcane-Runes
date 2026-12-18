#include "SpellClassifier.h"

#include <cctype>

namespace ArcaneRunes
{
	namespace
	{
		bool ContainsCaseInsensitive(std::string_view a_haystack, std::string_view a_needle)
		{
			if (a_needle.empty() || a_haystack.size() < a_needle.size()) {
				return false;
			}
			for (std::size_t i = 0; i <= a_haystack.size() - a_needle.size(); ++i) {
				bool match = true;
				for (std::size_t j = 0; j < a_needle.size(); ++j) {
					if (std::tolower(static_cast<unsigned char>(a_haystack[i + j])) !=
						std::tolower(static_cast<unsigned char>(a_needle[j]))) {
						match = false;
						break;
					}
				}
				if (match) {
					return true;
				}
			}
			return false;
		}

		float TierScaleFromMinSkill(std::int32_t a_minSkill) noexcept
		{
			if (a_minSkill >= 90) return 1.28f; // Master
			if (a_minSkill >= 75) return 1.18f; // Expert
			if (a_minSkill >= 50) return 1.08f; // Adept
			if (a_minSkill >= 25) return 1.00f; // Apprentice
			return 0.92f;                       // Novice
		}
	}

	SpellClassification SpellClassifier::Classify(const RE::MagicItem* a_spell, bool a_isDualCast)
	{
		SpellClassification out;
		if (!a_spell) {
			return out;
		}

		if (const char* name = a_spell->GetName(); name && name[0] != '\0') {
			out.spellName = name;
		} else {
			out.spellName = "<Unnamed Spell>";
		}

		const auto delivery = a_spell->GetDelivery();
		out.isSelfOrTouch = (delivery == RE::MagicSystem::Delivery::kSelf || delivery == RE::MagicSystem::Delivery::kTouch);
		const bool isStaff = (a_spell->GetSpellType() == RE::MagicSystem::SpellType::kStaffEnchantment);

		auto* costliest = a_spell->GetCostliestEffectItem();
		auto* mgef = costliest ? costliest->baseEffect : a_spell->GetAVEffect();

		if (!mgef) {
			out.school = a_isDualCast ? RuneSchool::kRitual : RuneSchool::kAlteration;
			out.isPalmPoseCast = !isStaff && (out.isSelfOrTouch || a_spell->IsTwoHanded());
			return out;
		}

		out.tierScale = TierScaleFromMinSkill(mgef->GetMinimumSkillLevel());

		const auto arch = mgef->GetArchetype();
		const auto resist = mgef->data.resistVariable;
		const auto skill = mgef->GetMagickSkill();
		const auto castingType = mgef->data.castingType;

		const bool isWard = mgef->HasKeywordString("MagicWard") ||
			mgef->data.primaryAV == RE::ActorValue::kWardPower ||
			ContainsCaseInsensitive(out.spellName, "ward");

		// Self/Touch buffs & heals (except Wards held forward like shields), Conjuration/Necromancy
		// windups, Turn/Banish spells, and non-concentration two-handed rituals turn the palm toward
		// the chest/player rather than pointing forward along crosshair aim. Staves always aim forward.
		const bool isConjurationPose =
			arch == RE::EffectArchetypes::ArchetypeID::kSummonCreature ||
			arch == RE::EffectArchetypes::ArchetypeID::kSpawnScriptedRef ||
			arch == RE::EffectArchetypes::ArchetypeID::kBoundWeapon ||
			arch == RE::EffectArchetypes::ArchetypeID::kReanimate ||
			arch == RE::EffectArchetypes::ArchetypeID::kCommandSummoned ||
			arch == RE::EffectArchetypes::ArchetypeID::kBanish ||
			arch == RE::EffectArchetypes::ArchetypeID::kSoulTrap ||
			(skill == RE::ActorValue::kConjuration && castingType != RE::MagicSystem::CastingType::kConcentration) ||
			ContainsCaseInsensitive(out.spellName, "conjure") ||
			ContainsCaseInsensitive(out.spellName, "summon") ||
			ContainsCaseInsensitive(out.spellName, "reanimate") ||
			ContainsCaseInsensitive(out.spellName, "soul trap") ||
			ContainsCaseInsensitive(out.spellName, "atronach") ||
			ContainsCaseInsensitive(out.spellName, "thrall");

		const bool isTurnOrBanishPose =
			arch == RE::EffectArchetypes::ArchetypeID::kTurnUndead ||
			ContainsCaseInsensitive(out.spellName, "banish") ||
			ContainsCaseInsensitive(out.spellName, "repel") ||
			ContainsCaseInsensitive(out.spellName, "expel") ||
			ContainsCaseInsensitive(out.spellName, "turn ");

		const bool isTwoHandedRitualPose =
			a_spell->IsTwoHanded() && castingType != RE::MagicSystem::CastingType::kConcentration;

		out.isPalmPoseCast = !isStaff && !isWard && (
			out.isSelfOrTouch ||
			isConjurationPose ||
			isTurnOrBanishPose ||
			isTwoHandedRitualPose);

		// Ritual / Master two-handed spells get the grand Ritual halo unless a more specific tag matches below
		if (a_spell->IsTwoHanded() && mgef->GetMinimumSkillLevel() >= 75) {
			out.school = RuneSchool::kRitual;
			return out;
		}

		// 1. Ward / Shield checks
		if (isWard) {
			out.school = RuneSchool::kWard;
			return out;
		}

		// 2. Elemental Destruction keywords & resists
		if (mgef->HasKeywordString("MagicDamageFire") || resist == RE::ActorValue::kResistFire) {
			out.school = RuneSchool::kFire;
			return out;
		}
		if (mgef->HasKeywordString("MagicDamageFrost") || resist == RE::ActorValue::kResistFrost) {
			out.school = RuneSchool::kFrost;
			return out;
		}
		if (mgef->HasKeywordString("MagicDamageShock") || resist == RE::ActorValue::kResistShock) {
			out.school = RuneSchool::kShock;
			return out;
		}

		// 3. Sun / Dawn Restoration
		if (mgef->HasKeywordString("MagicDamageSun") ||
			ContainsCaseInsensitive(out.spellName, "sun") ||
			ContainsCaseInsensitive(out.spellName, "stendarr") ||
			ContainsCaseInsensitive(out.spellName, "bane of the undead")) {
			out.school = RuneSchool::kSun;
			return out;
		}

		// 4. Poison / Venom / Disease
		if (mgef->HasKeywordString("MagicDamagePoison") ||
			resist == RE::ActorValue::kPoisonResist ||
			resist == RE::ActorValue::kResistDisease ||
			arch == RE::EffectArchetypes::ArchetypeID::kCurePoison ||
			ContainsCaseInsensitive(out.spellName, "poison") ||
			ContainsCaseInsensitive(out.spellName, "venom")) {
			out.school = RuneSchool::kPoison;
			return out;
		}

		// 5. Necromancy / Soul Trap / Reanimate
		if (arch == RE::EffectArchetypes::ArchetypeID::kReanimate ||
			arch == RE::EffectArchetypes::ArchetypeID::kSoulTrap ||
			ContainsCaseInsensitive(out.spellName, "reanimate") ||
			ContainsCaseInsensitive(out.spellName, "raise") ||
			ContainsCaseInsensitive(out.spellName, "thrall") ||
			ContainsCaseInsensitive(out.spellName, "soul") ||
			ContainsCaseInsensitive(out.spellName, "necrom") ||
			ContainsCaseInsensitive(out.spellName, "skeleton")) {
			out.school = RuneSchool::kNecromancy;
			return out;
		}

		// 6. Archetype fallbacks
		using Arch = RE::EffectArchetypes::ArchetypeID;
		switch (arch) {
		case Arch::kSummonCreature:
		case Arch::kBoundWeapon:
		case Arch::kCommandSummoned:
		case Arch::kBanish:
			out.school = RuneSchool::kConjuration;
			return out;
		case Arch::kCalm:
		case Arch::kDemoralize:
		case Arch::kFrenzy:
		case Arch::kInvisibility:
		case Arch::kRally:
			out.school = RuneSchool::kIllusion;
			return out;
		case Arch::kTurnUndead:
		case Arch::kCureDisease:
		case Arch::kCureParalysis:
			out.school = RuneSchool::kRestoration;
			return out;
		case Arch::kLight:
		case Arch::kTelekinesis:
		case Arch::kParalysis:
		case Arch::kDetectLife:
		case Arch::kSlowTime:
		case Arch::kOpen:
		case Arch::kLock:
			out.school = RuneSchool::kAlteration;
			return out;
		default:
			break;
		}

		// 7. Associated skill fallback (covers custom modded spells cleanly)
		switch (skill) {
		case RE::ActorValue::kDestruction:
			if (ContainsCaseInsensitive(out.spellName, "flame") || ContainsCaseInsensitive(out.spellName, "fire") || ContainsCaseInsensitive(out.spellName, "incinerat")) {
				out.school = RuneSchool::kFire;
			} else if (ContainsCaseInsensitive(out.spellName, "frost") || ContainsCaseInsensitive(out.spellName, "ice") || ContainsCaseInsensitive(out.spellName, "blizzard")) {
				out.school = RuneSchool::kFrost;
			} else if (ContainsCaseInsensitive(out.spellName, "lightning") || ContainsCaseInsensitive(out.spellName, "shock") || ContainsCaseInsensitive(out.spellName, "spark") || ContainsCaseInsensitive(out.spellName, "thunder")) {
				out.school = RuneSchool::kShock;
			} else {
				out.school = RuneSchool::kRitual;
			}
			break;
		case RE::ActorValue::kRestoration:
			out.school = RuneSchool::kRestoration;
			break;
		case RE::ActorValue::kConjuration:
			out.school = RuneSchool::kConjuration;
			break;
		case RE::ActorValue::kAlteration:
			out.school = RuneSchool::kAlteration;
			break;
		case RE::ActorValue::kIllusion:
			out.school = RuneSchool::kIllusion;
			break;
		default:
			out.school = RuneSchool::kRitual;
			break;
		}

		return out;
	}
}

#pragma once

#include "Config.h"

namespace ArcaneRunes
{
	struct SpellClassification
	{
		RuneSchool  school{ RuneSchool::kRitual };
		float       tierScale{ 1.0f };
		bool        isSelfOrTouch{ false };
		bool        isPalmPoseCast{ false };
		std::string spellName;
	};

	class SpellClassifier
	{
	public:
		[[nodiscard]] static SpellClassification Classify(const RE::MagicItem* a_spell, bool a_isDualCast = false);
	};
}

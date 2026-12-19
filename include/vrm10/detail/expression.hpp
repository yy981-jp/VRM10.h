#pragma once
#include <array>
#include <string_view>
namespace vrm10::detail {
inline constexpr std::array<std::string_view, 18> PresetExpressionNames{{
	"happy", "angry", "sad", "relaxed", "surprised",
	"aa", "ih", "ou", "ee", "oh",
	"blink", "blinkLeft", "blinkRight",
	"lookUp", "lookDown", "lookLeft", "lookRight",
	"neutral"
}};
inline constexpr std::array<std::string_view, 14> VrmAnimationPresetExpressionNames{{
	"happy", "angry", "sad", "relaxed", "surprised",
	"aa", "ih", "ou", "ee", "oh",
	"blink", "blinkLeft", "blinkRight", "neutral"
}};
inline bool isPresetExpressionName(std::string_view name) noexcept {
	for (const auto candidate : PresetExpressionNames) if (candidate == name) return true;
	return false;
}
inline bool isVrmAnimationPresetExpressionName(std::string_view name) noexcept {
	for (const auto candidate : VrmAnimationPresetExpressionNames) if (candidate == name) return true;
	return false;
}
} // namespace vrm10::detail

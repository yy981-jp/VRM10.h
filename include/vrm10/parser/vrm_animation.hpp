#pragma once
#include <vrm10/detail/expression.hpp>
#include <vrm10/detail/humanoid.hpp>
#include <vrm10/detail/json_reader.hpp>
#include <vrm10/model.hpp>
#include <string>
#include <utility>
namespace vrm10 {
namespace detail {
inline Result<VrmAnimationExpression> parseVrmAnimationExpression(const Json& json,const std::string& path) {
	if (auto object=requireObject(json,path); !object) return object.error();
	auto node=readRequiredUint32(json,"node",path);
	if (!node) return node.error();
	return VrmAnimationExpression{NodeIndex{node.value()}};
}
inline Result<VrmAnimationExpressions> parseVrmAnimationExpressions(const Json& json,const std::string& path) {
	if (auto object=requireObject(json,path); !object) return object.error();
	VrmAnimationExpressions result;
	const auto presetIt=json.find("preset");
	if (presetIt!=json.end()) {
		const auto presetPath=childPath(path,"preset");
		if (!presetIt->is_object()) return fail<VrmAnimationExpressions>(ErrorCode::InvalidType,presetPath,"Expected an object.");
		for (auto it=presetIt->begin();it!=presetIt->end();++it) {
			if (!isVrmAnimationPresetExpressionName(it.key())) return fail<VrmAnimationExpressions>(ErrorCode::InvalidValue,childPath(presetPath,it.key()),"Unknown or unsupported VRM Animation preset expression name.");
			auto expression=parseVrmAnimationExpression(it.value(),childPath(presetPath,it.key()));
			if (!expression) return expression.error();
			result.preset.emplace(it.key(),std::move(expression).value());
		}
	}
	const auto customIt=json.find("custom");
	if (customIt!=json.end()) {
		const auto customPath=childPath(path,"custom");
		if (!customIt->is_object()) return fail<VrmAnimationExpressions>(ErrorCode::InvalidType,customPath,"Expected an object.");
		for (auto it=customIt->begin();it!=customIt->end();++it) {
			if (isPresetExpressionName(it.key())) return fail<VrmAnimationExpressions>(ErrorCode::InvalidValue,childPath(customPath,it.key()),"Custom expression names must not reuse a VRM preset expression name.");
			auto expression=parseVrmAnimationExpression(it.value(),childPath(customPath,it.key()));
			if (!expression) return expression.error();
			result.custom.emplace(it.key(),std::move(expression).value());
		}
	}
	return result;
}
inline Result<VrmAnimationLookAt> parseVrmAnimationLookAt(const Json& json,const std::string& path) {
	if (auto object=requireObject(json,path); !object) return object.error();
	VrmAnimationLookAt result;
	if (json.find("node")!=json.end()) {
		auto node=readRequiredUint32(json,"node",path);
		if (!node) return node.error();
		result.node=NodeIndex{node.value()};
	}
	if (const auto it=json.find("offsetFromHeadBone");it!=json.end()) {
		auto offset=readFloatArray<3>(*it,childPath(path,"offsetFromHeadBone"),{},true);
		if (!offset) return offset.error();
		result.offsetFromHeadBone=offset.value();
	}
	return result;
}
} // namespace detail
inline Result<VrmAnimation> parseVrmAnimation(const nlohmann::json& json) {
	if (auto object=detail::requireObject(json,""); !object) return object.error();
	VrmAnimation result;
	auto version=detail::readRequiredString(json,"specVersion","");
	if (!version) return version.error();
	if (version.value()!="1.0") return Error{ErrorCode::UnsupportedVersion,"/specVersion","Only VRMC_vrm_animation specification version 1.0 is supported."};
	result.specVersion=std::move(version).value();
	if (const auto it=json.find("humanoid");it!=json.end()) {
		auto humanoid=detail::parseHumanoid(*it,"/humanoid",false);
		if (!humanoid) return humanoid.error();
		result.humanoid=std::move(humanoid).value();
	}
	if (const auto it=json.find("expressions");it!=json.end()) {
		auto expressions=detail::parseVrmAnimationExpressions(*it,"/expressions");
		if (!expressions) return expressions.error();
		result.expressions=std::move(expressions).value();
	}
	if (const auto it=json.find("lookAt");it!=json.end()) {
		auto lookAt=detail::parseVrmAnimationLookAt(*it,"/lookAt");
		if (!lookAt) return lookAt.error();
		result.lookAt=std::move(lookAt).value();
	}
	return result;
}
} // namespace vrm10

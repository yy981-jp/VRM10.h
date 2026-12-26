#pragma once
#include <vrm10/detail/json_reader.hpp>
#include <vrm10/model.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
namespace vrm10::detail {
struct HumanBoneEntry {
	std::string_view name;
	HumanBone bone;
	bool required;
};

inline constexpr std::array<HumanBoneEntry, HumanBoneCount> HumanBoneEntries{{
	{"hips", HumanBone::hips, true},
	{"spine", HumanBone::spine, true},
	{"chest", HumanBone::chest, false},
	{"upperChest", HumanBone::upperChest, false},
	{"neck", HumanBone::neck, false},
	{"head", HumanBone::head, true},
	{"leftEye", HumanBone::leftEye, false},
	{"rightEye", HumanBone::rightEye, false},
	{"jaw", HumanBone::jaw, false},
	{"leftUpperLeg", HumanBone::leftUpperLeg, true},
	{"leftLowerLeg", HumanBone::leftLowerLeg, true},
	{"leftFoot", HumanBone::leftFoot, true},
	{"leftToes", HumanBone::leftToes, false},
	{"rightUpperLeg", HumanBone::rightUpperLeg, true},
	{"rightLowerLeg", HumanBone::rightLowerLeg, true},
	{"rightFoot", HumanBone::rightFoot, true},
	{"rightToes", HumanBone::rightToes, false},
	{"leftShoulder", HumanBone::leftShoulder, false},
	{"leftUpperArm", HumanBone::leftUpperArm, true},
	{"leftLowerArm", HumanBone::leftLowerArm, true},
	{"leftHand", HumanBone::leftHand, true},
	{"rightShoulder", HumanBone::rightShoulder, false},
	{"rightUpperArm", HumanBone::rightUpperArm, true},
	{"rightLowerArm", HumanBone::rightLowerArm, true},
	{"rightHand", HumanBone::rightHand, true},
	{"leftThumbMetacarpal", HumanBone::leftThumbMetacarpal, false},
	{"leftThumbProximal", HumanBone::leftThumbProximal, false},
	{"leftThumbDistal", HumanBone::leftThumbDistal, false},
	{"leftIndexProximal", HumanBone::leftIndexProximal, false},
	{"leftIndexIntermediate", HumanBone::leftIndexIntermediate, false},
	{"leftIndexDistal", HumanBone::leftIndexDistal, false},
	{"leftMiddleProximal", HumanBone::leftMiddleProximal, false},
	{"leftMiddleIntermediate", HumanBone::leftMiddleIntermediate, false},
	{"leftMiddleDistal", HumanBone::leftMiddleDistal, false},
	{"leftRingProximal", HumanBone::leftRingProximal, false},
	{"leftRingIntermediate", HumanBone::leftRingIntermediate, false},
	{"leftRingDistal", HumanBone::leftRingDistal, false},
	{"leftLittleProximal", HumanBone::leftLittleProximal, false},
	{"leftLittleIntermediate", HumanBone::leftLittleIntermediate, false},
	{"leftLittleDistal", HumanBone::leftLittleDistal, false},
	{"rightThumbMetacarpal", HumanBone::rightThumbMetacarpal, false},
	{"rightThumbProximal", HumanBone::rightThumbProximal, false},
	{"rightThumbDistal", HumanBone::rightThumbDistal, false},
	{"rightIndexProximal", HumanBone::rightIndexProximal, false},
	{"rightIndexIntermediate", HumanBone::rightIndexIntermediate, false},
	{"rightIndexDistal", HumanBone::rightIndexDistal, false},
	{"rightMiddleProximal", HumanBone::rightMiddleProximal, false},
	{"rightMiddleIntermediate", HumanBone::rightMiddleIntermediate, false},
	{"rightMiddleDistal", HumanBone::rightMiddleDistal, false},
	{"rightRingProximal", HumanBone::rightRingProximal, false},
	{"rightRingIntermediate", HumanBone::rightRingIntermediate, false},
	{"rightRingDistal", HumanBone::rightRingDistal, false},
	{"rightLittleProximal", HumanBone::rightLittleProximal, false},
	{"rightLittleIntermediate", HumanBone::rightLittleIntermediate, false},
	{"rightLittleDistal", HumanBone::rightLittleDistal, false}
}};
inline Result<Humanoid> parseHumanoid(const Json& json, const std::string& path, bool allowEyeBones = true) {
	if (auto object = requireObject(json, path); !object) {
		return object.error();
	}
	const auto it = json.find("humanBones");
	const auto bonesPath = childPath(path, "humanBones");
	if (it == json.end()) {
		return fail<Humanoid>(ErrorCode::MissingField, bonesPath, "Required field is missing.");
	}
	if (!it->is_object()) {
		return fail<Humanoid>(ErrorCode::InvalidType, bonesPath, "Expected an object.");
	}

	if (!allowEyeBones) {
		if (it->find("leftEye") != it->end()) {
			return fail<Humanoid>(ErrorCode::InvalidValue, childPath(bonesPath, "leftEye"), "VRM Animation Humanoid must not define eye bones.");
		}
		if (it->find("rightEye") != it->end()) {
			return fail<Humanoid>(ErrorCode::InvalidValue, childPath(bonesPath, "rightEye"), "VRM Animation Humanoid must not define eye bones.");
		}
	}
	Humanoid result;
	for (const auto& entry : HumanBoneEntries) {
		const auto bonePath = childPath(bonesPath, entry.name);
		const auto boneIt = it->find(std::string(entry.name));
		if (boneIt == it->end()) {
			if (entry.required) {
				return fail<Humanoid>(ErrorCode::MissingField, bonePath, "Required humanoid bone is missing.");
			}
			continue;
		}
		if (!boneIt->is_object()) {
			return fail<Humanoid>(ErrorCode::InvalidType, bonePath, "Expected a human bone object.");
		}
		auto node = readRequiredUint32(*boneIt, "node", bonePath);
		if (!node) return node.error();
		result[entry.bone] = NodeIndex{node.value()};
	}
	return result;
}
struct HumanBoneHierarchyEntry {
	HumanBone bone;
	HumanBone parent;
	bool hasParent;
	bool parentRequired;
};

inline constexpr HumanBoneHierarchyEntry HumanBoneHierarchy[] = {
	{HumanBone::hips, HumanBone::hips, false, false},
	{HumanBone::spine, HumanBone::hips, true, true},
	{HumanBone::chest, HumanBone::spine, true, true},
	{HumanBone::upperChest, HumanBone::chest, true, true},
	{HumanBone::neck, HumanBone::upperChest, true, false},
	{HumanBone::head, HumanBone::neck, true, false},
	{HumanBone::leftEye, HumanBone::head, true, true},
	{HumanBone::rightEye, HumanBone::head, true, true},
	{HumanBone::jaw, HumanBone::head, true, true},
	{HumanBone::leftUpperLeg, HumanBone::hips, true, true},
	{HumanBone::leftLowerLeg, HumanBone::leftUpperLeg, true, true},
	{HumanBone::leftFoot, HumanBone::leftLowerLeg, true, true},
	{HumanBone::leftToes, HumanBone::leftFoot, true, true},
	{HumanBone::rightUpperLeg, HumanBone::hips, true, true},
	{HumanBone::rightLowerLeg, HumanBone::rightUpperLeg, true, true},
	{HumanBone::rightFoot, HumanBone::rightLowerLeg, true, true},
	{HumanBone::rightToes, HumanBone::rightFoot, true, true},
	{HumanBone::leftShoulder, HumanBone::upperChest, true, false},
	{HumanBone::leftUpperArm, HumanBone::leftShoulder, true, false},
	{HumanBone::leftLowerArm, HumanBone::leftUpperArm, true, true},
	{HumanBone::leftHand, HumanBone::leftLowerArm, true, true},
	{HumanBone::rightShoulder, HumanBone::upperChest, true, false},
	{HumanBone::rightUpperArm, HumanBone::rightShoulder, true, false},
	{HumanBone::rightLowerArm, HumanBone::rightUpperArm, true, true},
	{HumanBone::rightHand, HumanBone::rightLowerArm, true, true},
	{HumanBone::leftThumbMetacarpal, HumanBone::leftHand, true, true},
	{HumanBone::leftThumbProximal, HumanBone::leftThumbMetacarpal, true, true},
	{HumanBone::leftThumbDistal, HumanBone::leftThumbProximal, true, true},
	{HumanBone::leftIndexProximal, HumanBone::leftHand, true, true},
	{HumanBone::leftIndexIntermediate, HumanBone::leftIndexProximal, true, true},
	{HumanBone::leftIndexDistal, HumanBone::leftIndexIntermediate, true, true},
	{HumanBone::leftMiddleProximal, HumanBone::leftHand, true, true},
	{HumanBone::leftMiddleIntermediate, HumanBone::leftMiddleProximal, true, true},
	{HumanBone::leftMiddleDistal, HumanBone::leftMiddleIntermediate, true, true},
	{HumanBone::leftRingProximal, HumanBone::leftHand, true, true},
	{HumanBone::leftRingIntermediate, HumanBone::leftRingProximal, true, true},
	{HumanBone::leftRingDistal, HumanBone::leftRingIntermediate, true, true},
	{HumanBone::leftLittleProximal, HumanBone::leftHand, true, true},
	{HumanBone::leftLittleIntermediate, HumanBone::leftLittleProximal, true, true},
	{HumanBone::leftLittleDistal, HumanBone::leftLittleIntermediate, true, true},
	{HumanBone::rightThumbMetacarpal, HumanBone::rightHand, true, true},
	{HumanBone::rightThumbProximal, HumanBone::rightThumbMetacarpal, true, true},
	{HumanBone::rightThumbDistal, HumanBone::rightThumbProximal, true, true},
	{HumanBone::rightIndexProximal, HumanBone::rightHand, true, true},
	{HumanBone::rightIndexIntermediate, HumanBone::rightIndexProximal, true, true},
	{HumanBone::rightIndexDistal, HumanBone::rightIndexIntermediate, true, true},
	{HumanBone::rightMiddleProximal, HumanBone::rightHand, true, true},
	{HumanBone::rightMiddleIntermediate, HumanBone::rightMiddleProximal, true, true},
	{HumanBone::rightMiddleDistal, HumanBone::rightMiddleIntermediate, true, true},
	{HumanBone::rightRingProximal, HumanBone::rightHand, true, true},
	{HumanBone::rightRingIntermediate, HumanBone::rightRingProximal, true, true},
	{HumanBone::rightRingDistal, HumanBone::rightRingIntermediate, true, true},
	{HumanBone::rightLittleProximal, HumanBone::rightHand, true, true},
	{HumanBone::rightLittleIntermediate, HumanBone::rightLittleProximal, true, true},
	{HumanBone::rightLittleDistal, HumanBone::rightLittleIntermediate, true, true}
};

inline const HumanBoneHierarchyEntry* findHumanBoneHierarchy(HumanBone bone) noexcept {
	for (const auto& entry : HumanBoneHierarchy) {
		if (entry.bone == bone) return &entry;
	}
	return nullptr;
}

inline std::string_view humanBoneName(HumanBone bone) noexcept {
	for (const auto& entry : HumanBoneEntries) {
		if (entry.bone == bone) return entry.name;
	}
	return "unknown";
}

} // namespace vrm10::detail

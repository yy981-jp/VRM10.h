#include <vrm10/vrm10.hpp>
#include <nlohmann/json.hpp>
#include <iostream>
#include <string>
namespace {
using Json=nlohmann::json; int failures=0;
void check(bool v,const std::string& s){if(!v){++failures;std::cerr<<"FAIL: "<<s<<'\n';}}
bool hasIssue(const vrm10::ValidationReport&r,const std::string& c){for(const auto&i:r.issues)if(i.code==c)return true;return false;}
Json fixture(){return Json::parse(R"json({
"specVersion":"1.0",
"humanoid":{"humanBones":{"hips":{"node":0},"spine":{"node":1},"head":{"node":2},
"leftUpperLeg":{"node":3},"leftLowerLeg":{"node":4},"leftFoot":{"node":5},
"rightUpperLeg":{"node":6},"rightLowerLeg":{"node":7},"rightFoot":{"node":8},
"leftUpperArm":{"node":9},"leftLowerArm":{"node":10},"leftHand":{"node":11},
"rightUpperArm":{"node":12},"rightLowerArm":{"node":13},"rightHand":{"node":14}}},
"expressions":{"preset":{"happy":{"node":15},"blinkLeft":{"node":16}},"custom":{"customSmile":{"node":17}}},
"lookAt":{"node":18,"offsetFromHeadBone":[0.0,0.06,0.0]}
})json");}
Json gltfFixture(){
	Json g;g["nodes"]=Json::array();
	g["nodes"].push_back({{"children",{1,3,6}}});g["nodes"].push_back({{"children",{2,9,12}}});g["nodes"].push_back(Json::object());
	g["nodes"].push_back({{"children",{4}}});g["nodes"].push_back({{"children",{5}}});g["nodes"].push_back(Json::object());
	g["nodes"].push_back({{"children",{7}}});g["nodes"].push_back({{"children",{8}}});g["nodes"].push_back(Json::object());
	g["nodes"].push_back({{"children",{10}}});g["nodes"].push_back({{"children",{11}}});g["nodes"].push_back(Json::object());
	g["nodes"].push_back({{"children",{13}}});g["nodes"].push_back({{"children",{14}}});g["nodes"].push_back(Json::object());
	for(int i=0;i<4;++i)g["nodes"].push_back(Json::object());
	g["animations"]=Json::array({{{"channels",Json::array({
		{{"target",{{"node",0},{"path","translation"}}}},
		{{"target",{{"node",1},{"path","rotation"}}}},
		{{"target",{{"node",15},{"path","translation"}}}},
		{{"target",{{"node",18},{"path","rotation"}}}}
	})}}});return g;
}
void parserTests(){
	auto p=vrm10::parseVrmAnimation(fixture());check(bool(p),"valid extension parses");
	if(p){check(p.value().humanoid.has_value(),"Humanoid set");check(p.value().expressions->preset.count("happy")==1,"preset loaded");check(p.value().lookAt->node&&p.value().lookAt->node->value==18,"LookAt node loaded");}
	check(bool(vrm10::parseVrmAnimation(Json{{"specVersion","1.0"}})),"all optional parts may be omitted");
	auto lookAtWithoutFields=Json{{"specVersion","1.0"},{"lookAt",Json::object()}};
	check(bool(vrm10::parseVrmAnimation(lookAtWithoutFields)),"LookAt fields may both be omitted");
	auto lookAtWithNode=lookAtWithoutFields;lookAtWithNode["lookAt"]["node"]=18;
	check(bool(vrm10::parseVrmAnimation(lookAtWithNode)),"LookAt offset may be omitted");
	auto lookAtWithOffset=lookAtWithoutFields;lookAtWithOffset["lookAt"]["offsetFromHeadBone"]={0.0,0.06,0.0};
	check(bool(vrm10::parseVrmAnimation(lookAtWithOffset)),"LookAt node may be omitted");
	auto v=vrm10::parseVrmAnimation(Json::object());check(!v&&v.error().code==vrm10::ErrorCode::MissingField,"specVersion required");
	auto bad=fixture();bad["humanoid"]["humanBones"].erase("leftHand");check(!vrm10::parseVrmAnimation(bad),"required bone required");
	bad=fixture();bad["humanoid"]["humanBones"]["leftEye"]={{"node",19}};check(!vrm10::parseVrmAnimation(bad),"Eye bone forbidden");
	bad=fixture();bad["expressions"]["preset"]["lookUp"]={{"node",20}};check(!vrm10::parseVrmAnimation(bad),"LookUp preset forbidden");
	bad=fixture();bad["expressions"]["custom"]["blink"]={{"node",20}};check(!vrm10::parseVrmAnimation(bad),"reserved custom name forbidden");
	bad=fixture();bad["lookAt"]["node"]="18";check(!vrm10::parseVrmAnimation(bad),"LookAt node type checked when present");
	bad=fixture();bad["lookAt"]["offsetFromHeadBone"]={0.0,1.0};check(!vrm10::parseVrmAnimation(bad),"LookAt offset length checked");
}
void validatorTests(){
	auto p=vrm10::parseVrmAnimation(fixture());check(bool(p),"validator input parses");if(!p)return;
	auto g=gltfFixture();check(vrm10::validate(p.value(),g).empty(),"valid hierarchy and channel paths pass");
	auto withoutLookAtNode=vrm10::parseVrmAnimation(Json{{"specVersion","1.0"},{"lookAt",Json::object()}});
	check(bool(withoutLookAtNode),"LookAt without node parses for validation");
	if(withoutLookAtNode){
		auto noLookAtTarget=gltfFixture();noLookAtTarget["animations"][0]["channels"][3]["target"]["path"]="scale";
		check(!hasIssue(vrm10::validate(withoutLookAtNode.value(),noLookAtTarget),"vrma-look-at-animation-path-invalid"),"LookAt channel validation is skipped without a node");
	}
	auto x=p.value();x.expressions->preset["happy"].node=vrm10::NodeIndex{99};
	check(hasIssue(vrm10::validate(x,g),"node-index-out-of-range"),"bad node index reported");
	x=p.value();(*x.humanoid)[vrm10::HumanBone::leftHand]=vrm10::NodeIndex{10};
	check(hasIssue(vrm10::validate(x,g),"duplicate-humanoid-node"),"duplicate bone mapping reported");
	x=p.value();(*x.humanoid)[vrm10::HumanBone::leftEye]=vrm10::NodeIndex{19};
	check(hasIssue(vrm10::validate(x,g),"humanoid-eye-bone-not-allowed"),"manual Eye mapping rejected");
	g["animations"][0]["channels"].push_back({{"target",{{"node",2},{"path","translation"}}}});
	g["animations"][0]["channels"].push_back({{"target",{{"node",15},{"path","rotation"}}}});
	g["animations"][0]["channels"].push_back({{"target",{{"node",18},{"path","scale"}}}});
	auto report=vrm10::validate(p.value(),g);
	check(hasIssue(report,"vrma-humanoid-animation-path-invalid"),"invalid Humanoid path rejected");
	check(hasIssue(report,"vrma-expression-animation-path-invalid"),"invalid Expression path rejected");
	check(hasIssue(report,"vrma-look-at-animation-path-invalid"),"invalid LookAt path rejected");
}
}
int main(){parserTests();validatorTests();if(failures){std::cerr<<failures<<" test(s) failed.\n";return 1;}std::cout<<"VRMA tests passed.\n";return 0;}

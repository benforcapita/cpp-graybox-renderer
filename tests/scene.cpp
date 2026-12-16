#include "manifest.h"

#include <cassert>

int main() {
    auto input=readScene("scenes/placeholder.json");
    auto doc=Json::parse(input);
    std::vector<Issue> issues;
    auto scene=validate(Json::parse(doc.dump()),issues,true);
    assert(issues.empty() && scene.objects.size()==4 && scene.shots.size()==3);
    assert(scene.objects[2].color.x==217 && scene.objects[2].color.y==83);
    assert(fileHash("scenes/placeholder.json")==sha256(input.data(),input.size()));
    auto& root=std::get<Json::Object>(doc.value);
    root["future"]=true;
    validate(doc,issues);
    assert(issues.size()==1 && issues.front().warning);
    issues.clear();
    root["name"]="../invalid";
    root["version"]=0;
    validate(doc,issues,true);
    assert(issues.size()==3);
    for (auto& issue:issues) assert(!issue.warning);
}

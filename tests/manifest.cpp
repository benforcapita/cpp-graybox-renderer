#include "manifest.h"

#include <cassert>

int main(int argc,char** argv) {
    if (argc==1) return 0; // The integration test supplies the rendered directories.
    assert(argc==5);
    std::filesystem::path root=argv[2];
    int start=std::stoi(argv[3]),end=std::stoi(argv[4]);
    auto file=Json::parse(readScene((root/"manifest.json").string()));
    auto& m=std::get<Json::Object>(file.value);
    assert(m.at("status").dump()=="\"COMPLETE\"");
    assert(m.at("scene_sha256").dump()==Json(fileHash(argv[1])).dump());
    assert(m.at("shots").as<Json::Array>()->size()==3);
    assert(*m.at("range").find("start")->as<double>()==start);
    assert(*m.at("range").find("end")->as<double>()==end);
    assert(*m.at("frame_count").as<double>()==end-start+1);
    auto& outputs=*m.at("outputs").as<Json::Array>();
    assert(outputs.size()==(start==45 ? 7 : 1));
    for (auto& entry:outputs) {
        auto path=root/ *entry.find("path")->as<std::string>();
        assert(fileHash(path)==*entry.find("sha256")->as<std::string>());
    }
}

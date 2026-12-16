#include "json.h"

#include <cassert>

int main() {
    auto scene = Json::parse(R"({"objects":[{"id":"hero","keys":[{"frame":0,"position":[-3,0,0]}]}],
        "shots":[{"name":"\u2603\ud83d\ude80","frames":48}],"extra":[true,false,null,-1.5e-2,"\"\\\b\f\n\r\t"]})");
    assert(scene.dump().find(u8"\u2603\U0001F680") != std::string::npos);
    assert(Json::parse(scene.dump()).dump() == scene.dump());
    for (auto bad : {"[1,]", "01", "1.", "1e+", "true false", "\"\\ud800\"", "\"\\x\"",
                     "\"\xc0\x80\"", "{\"a\":1,\"a\":2}", "1e999", ""}) {
        try { Json::parse(std::string("\n") + bad); assert(false); }
        catch (const JsonError& e) { assert(std::string(e.what()).find("line 2, column ") == 0); }
    }
}

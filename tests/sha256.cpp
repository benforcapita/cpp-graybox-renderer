#include "manifest.h"

#include <cassert>

int main() {
    assert(sha256("",0)=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    std::string message(1000000,'a');
    assert(sha256(message.data(),message.size())=="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

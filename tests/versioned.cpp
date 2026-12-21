// SPDX-License-Identifier: MIT
#include <pm/vst3/identity.hpp>
#include <cassert>
#include <string_view>
using namespace pm::vst3;
static_assert(id(0x010300, false) != id(0x010300, true));
static_assert(id(0x010301, false) != id(0x010300, false));
static_assert(id(0x010300, false) != id(0x020300, false));
static_assert(id(0x010300, false) != id(0x010400, false));
static_assert(id(0xffffff, false) != id(0, true));
static_assert(id(0x010300, false) == 0x80010300u);
int main() {
    assert(std::string_view(display("Cuero Multi", 0x01030a).data()) == "Cuero Multi 1.3.10");
    assert(std::string_view(display("Foundry", 0xffffff).data()) == "Foundry 255.255.255");
}

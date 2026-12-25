// stashgold: 1.06b's limit for the three places that get it, D2R's for every other, and no room above the limit.
#include "stash_gold.cpp"

#include "fake_engine.h"

namespace {

int g_failed = 0;
void Check(int32_t got, int32_t want, const char* what) {
    if (got != want) {
        std::printf("FAILED: %s: %d, not %d\n", what, got, want);
        ++g_failed;
    }
}

int32_t g_level = 1, g_gold = 0;
auto Stat(d2r::Unit*, int32_t stat, int32_t) noexcept -> int32_t { return stat == 12 ? g_level : stat == 15 ? g_gold : -1; }

}  // namespace

int main() {
    using namespace stash_gold;
    d2r::api.unitStat = Stat;
    int32_t player = 0;
    auto* unit = reinterpret_cast<d2r::Unit*>(&player);
    const uint64_t shown = Shown.rva + 5, client = ClientDeposit.rva + 5, server = ServerDeposit.rva + 5;

    Check(Limit(1), 50'000, "level 1");
    Check(Limit(9), 50'000, "level 9");
    Check(Limit(10), 100'000, "level 10");
    Check(Limit(99), 500'000, "level 99");

    g_level = 25, g_gold = 40'000;
    for (const uint64_t from : {shown, client, server}) {
        Check(Answer(from, unit), 150'000, "the limit of level 25");
    }
    g_gold = 700'000;
    Check(Answer(shown, unit), 150'000, "a stash over the limit still shows the limit");
    Check(Answer(client, unit) - g_gold, 0, "and has no room on the client");
    Check(Answer(server, unit) - g_gold, 0, "nor on the server");
    // Both loaders, a payment, a withdrawal and a death: these empty a stash above the answer.
    for (const uint64_t from : {0x4207c4, 0x53128f, 0x541835, 0x4bb367, 0x425df8}) {
        Check(Answer(from, unit), 2'500'000, "a check of the total keeps D2R's limit");
    }
    Check(Answer(shown, nullptr), 2'500'000, "no unit yet");

    // The call itself: three stand-in callers in an image call the getter's code, as the game does.
    uint8_t* image = fake_engine::Image();
    fake_engine::Set(GetterRva, OnGetter);
    const auto callFrom = [image, unit](uint64_t rva) {
        const uint8_t enter[] = {0x48, 0x83, 0xec, 0x28}, leave[] = {0x48, 0x83, 0xc4, 0x28, 0xc3};  // sub rsp,40 / add / ret
        const auto offset = static_cast<int32_t>(GetterRva - (rva + 5));
        std::memcpy(image + rva - 4, enter, sizeof(enter));
        image[rva] = 0xe8;
        std::memcpy(image + rva + 1, &offset, sizeof(offset));
        std::memcpy(image + rva + 5, leave, sizeof(leave));
        return reinterpret_cast<int32_t (*)(d2r::Unit*)>(image + rva - 4)(unit);
    };
    Check(callFrom(Shown.rva), 150'000, "called from the stash window");
    Check(callFrom(ServerDeposit.rva), g_gold, "called from the server's deposit");
    Check(callFrom(0x4207bf), 2'500'000, "called from the loader");
    return g_failed;
}

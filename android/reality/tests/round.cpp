// [CHOSEN, not recovered] Exercise the same local result writer as the Android host.
#include "../native/ThorRound.h"
#include <cassert>
#include <fstream>

int main(int argc, char** argv)
{
    assert(argc == 2);
    const char* base = argv[1];
    assert(!thorpr::writeRound(base, "test_map", 64, 0, 1, 0, 0, 0, 0, 300));
    assert(!thorpr::writeRound(base, "test_map", 64, 1, 1, 0, 0, 0, 0, 0));
    assert(!thorpr::writeRound(base, "test\tmap", 64, 1, 1, 0, 0, 0, 0, 300));
    assert(thorpr::writeRound(base, "test_map", 64, 2, 2, 46, 5, 10, 2, 9600));
    assert(thorpr::writeRound(base, "night", 128, 1, 0, -6, -2, 0, 1, 123));
    const char* expected[] = {"\ttest_map\t64\t2\t2\t46\t5\t10\t2\t320",
                              "\tnight\t128\t1\t0\t-6\t-2\t0\t1\t4"};
    for (int i = 0; i < 2; ++i) {
        const std::string name = std::string(base) + "-" + std::to_string(i + 1) + ".round";
        assert(::access((name + ".part").c_str(), F_OK) != 0);
        std::ifstream in(name);
        std::string line;
        assert(std::getline(in, line) && !in.eof());
        assert(line.compare(0, 4, "PR1\t") == 0);
        assert(std::atoll(line.c_str() + 4) > 0);
        assert(line.substr(line.find('\t', 4)) == expected[i]);
        assert(!std::getline(in, line));
    }
    std::puts("PR round results passed for victory, draw, rejected rows and atomic commit.");
}

#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

#include "launch_args.h"

static void check(const std::string &line, const std::vector<std::string> &expected)
{
    assert(split_arguments(line) == expected);
}

int main()
{
    check("", {});
    check("   ", {});
    check("--mute --desktop 2", {"--mute", "--desktop", "2"});
    check("--disc \"C:/Mi Carpeta/x\"", {"--disc", "C:/Mi Carpeta/x"});
    check("\"\"", {""});
    check("a \"\" b", {"a", "", "b"});
    check("--mute\t--desktop\t2", {"--mute", "--desktop", "2"});
    check("--disc \"C:/Mi Carpeta", {"--disc", "C:/Mi Carpeta"});
    check("  --mute   --desktop  ", {"--mute", "--desktop"});
    check("\"a\tb\"", {"a\tb"});
    std::printf("launch_args_test ok\n");
    return 0;
}

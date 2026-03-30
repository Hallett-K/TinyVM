#include "cpu.h"

int main(int argc, char** argv)
{
    if (argc == 2)
    {
        printf("USAGE: TVM path-to-rom");
        return 1;
    }

    std::string file_path;
    if (argc == 1)
    {
        file_path = "out.bin";
    }
    else
    {
        file_path = argv[1];
    }

    CPU cpu;
    cpu.LoadFile(file_path);

    int i = 0;
    while (cpu.IsRunning())
    {
        cpu.step();
        i++;
    }

    return 0;
}
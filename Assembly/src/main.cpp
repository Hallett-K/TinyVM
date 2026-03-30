#include <iostream>

#include "assembler.h"

void printUsage()
{
    printf("Usage: TVMAssembler [assemble/disassemble] path-to-input-file path-to-output-file");
}

int main(int argc, char** argv)
{
    Assembler assembler;

    std::string inputFilePath;
    std::string outputFilePath;
    std::string function;
    if (argc == 1)
    {
        inputFilePath = "test.txt";
        outputFilePath = "out.bin";
    }
    else if (argc != 4)
    {
        printUsage();
        return 1;
    }
    else
    {
        function = argv[1];
        inputFilePath = argv[2];
        outputFilePath = argv[3];

        if (function != "assemble" && function != "disassemble")
        {
            printUsage();
            return 1;
        }
    }
    
    if (function == "assemble")
    {
        std::vector<uint8_t> outputBytes = assembler.assemble(inputFilePath);

        std::ofstream file(outputFilePath, std::ios::out | std::ios::binary);
        if (!file.is_open())
        {
            printf("ERROR: Failed to create output file!\n");
            return 1;
        }

        file.write((const char*)outputBytes.data(), outputBytes.size());
        file.close();
        printf("Outputted to %s", outputFilePath.c_str());
    }
    else if (function == "disassemble")
    {
        std::string disassembled = assembler.disassemble(inputFilePath);

        std::ofstream file(outputFilePath, std::ios::out);
        if (!file.is_open())
        {
            printf("ERROR: Failed to create output file!\n");
            return 1;
        }

        file.write(disassembled.c_str(), disassembled.size());
        file.close();
        printf("Outputted to %s", outputFilePath.c_str());
    }
}
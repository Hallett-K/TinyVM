#pragma once

#include <cstdint>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

class Assembler
{
public:
    Assembler();
    ~Assembler() = default;

    std::vector<uint8_t> assemble(const std::string& path);
    std::string disassemble(const std::string& path);
private:
    struct ParsedLine
    {
        std::vector<std::string> operands = {};
        std::string opcode = "";
        std::string label = "";
        uint8_t bank = 0;
        uint8_t address = 0;
    };

    struct OpInfo
    {
        uint8_t opcode;
        uint8_t operands;
    };

private:
    std::string trim(const std::string& input);
    std::vector<std::string> tokenize(const std::string& input);
    int parseNumber(const std::string& input);
    uint8_t parseRegister(const std::string& input);
    uint8_t determineOpcode(const ParsedLine& input);
    
    std::unordered_map<std::string, OpInfo> m_opcodeNames;
    std::unordered_map<uint8_t, std::string> m_opcodeValuesToNames;
};
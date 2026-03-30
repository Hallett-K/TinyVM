#include "assembler.h"

Assembler::Assembler()
{
    m_opcodeNames = {
        {"NOP", {0x00, 0}},

        {"LDA", {0x10, 1}}, // Estimated opcode
        {"STA", {0x13, 1}}, // Estimated opcode

        {"ADD", {0x20, 1}},
        {"SUB", {0x21, 1}},
        {"SHL", {0x22, 1}},
        {"SHR", {0x23, 1}},
        {"RTL", {0x24, 1}},
        {"RTR", {0x25, 1}},
        {"CMP", {0x26, 1}},
        {"AND", {0x27, 1}},
        {"OR", {0x28, 1}},
        {"XOR", {0x29, 1}},

        {"JMP", {0x30, 1}},
        {"JZ", {0x31, 1}},
        {"JNZ", {0x32, 1}},
        {"JC", {0x33, 1}},
        {"JNC", {0x34, 1}},
        {"JS", {0x35, 1}},
        {"JNS", {0x36, 1}},
        {"JV", {0x37, 1}},
        {"JNV", {0x38, 1}},
        {"JBA", {0x39, 2}}, // Estimated opcode

        {"HLT", {0xF0, 0}},
        {"SLP", {0xF1, 1}},
        {"RST", {0xFF, 0}},
    };

    m_opcodeValuesToNames = {
        { 0x10, "LDA" },
        { 0x11, "LDA" },
        { 0x12, "LDA" },
        { 0x13, "STA" },
        { 0x14, "STA" },
        
        { 0x20, "ADD" },
        { 0x21, "SUB" },
        { 0x22, "SHL" },
        { 0x23, "SHR" },
        { 0x24, "RTL" },
        { 0x25, "RTR" },
        { 0x26, "CMP" },
        { 0x27, "AND" },
        { 0x28, "OR" },        
        { 0x29, "XOR" },

        { 0x30, "JMP" },
        { 0x31, "JZ" },
        { 0x32, "JNZ" },
        { 0x33, "JC" },
        { 0x34, "JNC" },
        { 0x35, "JS" },
        { 0x36, "JNS" },
        { 0x37, "JV" },
        { 0x38, "JNV" },
        { 0x39, "JBA" },
        { 0x3A, "JBA" },

        { 0xF0, "HLT" },
        { 0xF1, "SLP" },
        { 0xFF, "RST" }
    };
}

std::string Assembler::trim(const std::string& input)
{
    if (input.empty())
    {
        return "";
    }
    std::string str = input;
    size_t semicolon = input.find(';');
    str = (semicolon == std::string::npos ? str : str.substr(0, semicolon));

    size_t start = 0;
    while (start < str.size() && std::isspace(str[start]))
    {
        start++;
    }

    size_t end = str.size() - 1;
    while (end > start && std::isspace(str[end]))
    {
        end--;
    }

    return str.substr(start, end - start + 1);
}

std::vector<std::string> Assembler::tokenize(const std::string& input)
{
    std::vector<std::string> tokens;
    std::string current;
    bool comma = false;

    for (char c : input)
    {
        if (std::isspace(c) || c == ',')
        {
            if (c == ',')
            {
                if (comma)
                {
                    // TODO: Error
                    return {};
                }
                comma = true;
            }

            if (!current.empty())
            {
                tokens.push_back(current);
                comma = false;
                current.clear();
            }
        }
        else
        {
            current.push_back(c);
        }
    }

    if (!current.empty())
    {
        tokens.push_back(current);
    }

    return tokens;
}

int Assembler::parseNumber(const std::string& input)
{
    std::string str = input;
    if (input.empty())
    {
        return 0;
    }

    if (input[0] == '$')
    {
        str = str.substr(1);
    }

    int base = 10;
    if (str.rfind("0x", 0) == 0)
    {
        str = str.substr(2);
        base = 16;
    }

    if (str.empty())
    {
        printf("ERROR: Trying to parse empty number!\n");
        return 0;
    }

    for (char c : str)
    {
        if (std::isxdigit(c) && !std::isdigit(c) && base == 10)
        {
            printf("ERROR: Found hex digits in decimal number %s\n", str.c_str());
            return 0;
        }
        if (!std::isxdigit(c))
        {
            printf("ERROR: Invalid number %s", str.c_str());
            return 0;
        }
    }

    return std::stoi(str, nullptr, base);
}

uint8_t Assembler::parseRegister(const std::string& input)
{
    uint8_t out = (char)input[0] - 'A';
    if (out > 4)
    {
        printf("WARNING: Invalid register %s, assuming B", input.c_str());
        out = 1;
    }
    return out;
}

uint8_t Assembler::determineOpcode(const ParsedLine& input)
{
    const std::string& op1 = input.operands[0];
    
    if (input.opcode == "JBA")
    {
        const std::string& op = input.operands[1];
        if (op[0] == '$')
        {
            return 0x39;
        }
        else if (op[0] == '[')
        {
            printf("Invalid operand %s for opcode JBA", op.c_str());
            return 0;
        }
        else
        {
            return 0x3A;
        }
    }

    if (op1[0] == '$') // Immediate
    {
        if (input.opcode == "LDA")
        {
            return 0x10;
        }
        else if (input.opcode == "STA")
        {
            printf("ERROR: Invalid operand %s for STA", op1.c_str());
            return 0;
        }
    }
    else if (op1[0] == '[') // Memory
    {
        return (input.opcode == "LDA" ? 0x12 : 0x14);
    }
    else // Register
    {
        return (input.opcode == "LDA" ? 0x11 : 0x13);
    }

    return 0;
}

std::vector<uint8_t> Assembler::assemble(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        return {};
    }

    uint8_t currentBank = 0;
    std::unordered_map<std::string, uint8_t> labels;
    uint8_t pc[32] = {0};
    std::vector<uint8_t> outputBytes;
    std::vector<ParsedLine> lines;

    // STEP 1: Parse lines, note bank numbers and labels
    std::string line;
    while (std::getline(file, line))
    {
        ParsedLine pl;
        pl.bank = currentBank;
        line = trim(line);
        if (line.empty() || line[0] == ';')
        {
            continue;
        }

        auto tokens = tokenize(line);
        if (tokens.empty())
        {
            continue;
        }

        if (tokens[0] == ".BANK")
        {
            if (tokens.size() != 2)
            {
                // TODO: Error
                return {};
            }

            currentBank = parseNumber(tokens[1]);
            if (currentBank > 31)
            {
                printf("Bank number %i out of range! Setting bank to 0\n", currentBank);
                currentBank = 0;
            }

            continue;
        }
        else if (tokens.size() == 1 && tokens[0].back() == ':')
        {
            std::string label = tokens[0].substr(0, tokens[0].size() - 1);
            if (labels.find(label) != labels.end())
            {
                printf("ERROR: Label %s already defined!\n", label.c_str());
                return {};
            }
            labels[label] = 0xFF;

            pl.label = label;
        }
        else
        {
            pl.opcode = tokens[0];
            for (int i = 1; i < tokens.size(); i++)
            {
                pl.operands.push_back(tokens[i]);
            }
        }

        lines.push_back(pl);
    }

    // Step 2: Fill addresses and label locations
    for (auto& pl : lines)
    {
        uint8_t bank = pl.bank;
        
        if (!pl.label.empty())
        {
            labels[pl.label] = pc[bank];
            pl.address = pc[bank];
            continue;
        }

        if (!pl.opcode.empty())
        {
            pl.address = pc[bank];
            auto it = m_opcodeNames.find(pl.opcode);
            if (it == m_opcodeNames.end())
            {
                printf("ERROR: Unknown Opcode %s\n", pl.opcode.c_str());
                return {};
            }

            const OpInfo& opcodeInfo = m_opcodeNames[pl.opcode];
            if (pl.operands.size() != opcodeInfo.operands)
            {
                printf("ERROR: Opcode %s expected %i operands, %zi provided\n", pl.opcode.c_str(), opcodeInfo.operands, pl.operands.size());
                return {};
            }

            pc[bank] += opcodeInfo.operands + 1;
        }
    }

    uint8_t lastBank = 0xFF;
    for (const auto& pl : lines)
    {
        if (pl.bank != lastBank)
        {
            outputBytes.push_back(0xFE);
            outputBytes.push_back(pl.bank);
            lastBank = pl.bank;
        }

        if (!pl.opcode.empty())
        {
            auto it = m_opcodeNames.find(pl.opcode);
            const OpInfo& info = it->second;

            uint8_t opcode = info.opcode;
            if (pl.opcode == "LDA" || pl.opcode == "STA" || pl.opcode == "JBA")
            {
                opcode = determineOpcode(pl);
            }

            outputBytes.push_back(opcode);

            for (const std::string& operand : pl.operands)
            {
                uint8_t operandByte = 0;
                if (operand.size() == 1 && std::isalpha(operand[0]))
                {
                    operandByte = parseRegister(operand);
                }
                else if (operand.front() == '[' && operand.back() == ']')
                {
                    operandByte = parseNumber(operand.substr(1, operand.size() - 2));
                }
                else if (labels.count(operand))
                {
                    operandByte = labels[operand];
                }
                else
                {
                    operandByte = parseNumber(operand);
                }

                outputBytes.push_back(operandByte);
            }
        }
    }

    return outputBytes;
}

std::string Assembler::disassemble(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    std::streampos fileSize;

    file.seekg(0, std::ios::end);
    fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // reserve capacity
    std::vector<uint8_t> bytes(fileSize);
    file.read(reinterpret_cast<char*>(bytes.data()), fileSize);

    file.close();

    std::string output;
    for (int i = 0; i < bytes.size(); i++)
    {
        if (bytes[i] == 0xFE)
        {
            output += ".BANK " + std::to_string(bytes[i + 1]) + '\n';
            i++;
            continue;
        }
        else
        {
            std::string name = "NOP";
            if (m_opcodeValuesToNames.count(bytes[i]) != 0)
            {
                name = m_opcodeValuesToNames[bytes[i]];
            }

            output += name;
            const OpInfo& opInfo = m_opcodeNames[name];
            if (opInfo.operands > 0)
            {
                for (int j = 0; j < opInfo.operands; j++)
                {
                    i++;
                    output += " " + std::to_string(bytes[i]);
                }
            }
            output += '\n';
        }
    }
    return output;
}
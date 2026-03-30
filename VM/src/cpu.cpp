#include "cpu.h"

#define memclear(x) memset(x, 0, sizeof(x))

CPU::CPU()
{
    reset();
}

void CPU::LoadBytes(const std::vector<uint8_t>& bytes)
{
    if (bytes.empty())
    {
        return;
    }
    uint8_t bank = 0xFF;
    uint8_t addr[32] = {0};
    for (int i = 0; i < bytes.size(); i++)
    {
        if (bytes[i] == 0xFE)
        {
            // Bank switch
            bank = bytes[i + 1];
            i++;
            continue;
        }

        if (bank == 0xFF)
        {
            printf("ERROR: Attempting to write out of bounds!\n");
            return;
        }

        m_memory[bank * BANK_SIZE + addr[bank]] = bytes[i];
        addr[bank]++;
    }
}

void CPU::LoadFile(const std::string& filePath)
{
    std::ifstream file(filePath, std::ios::binary);
    std::streampos fileSize;

    file.seekg(0, std::ios::end);
    fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // reserve capacity
    std::vector<uint8_t> vec(fileSize);
    file.read(reinterpret_cast<char*>(vec.data()), fileSize);

    file.close();

    LoadBytes(vec);
}

void CPU::reset()
{
    memclear(m_registers);
    memclear(m_memory);
    m_running = 1;
    m_sleepTimer = 0;

    int i = 0;
}

void CPU::step()
{
    if (m_sleepTimer > 0)
    {
        m_sleepTimer--;
        return;
    }
    uint8_t instruction = fetch();
    //printf("%i\n", instruction);
    execute(instruction);
    DebugRegisters();
    printf("\n");
}

uint8_t& CPU::reg(RegisterNames r)
{
    return m_registers[(size_t)r];
}

uint8_t& CPU::mem(uint8_t addr)
{
    return m_memory[(reg(RegisterNames::BNK) & 0x1F) * BANK_SIZE + addr];
}

uint8_t& CPU::mem_db(uint8_t addr)
{
    return m_memory[(reg(RegisterNames::RegE) & 0x1F) * BANK_SIZE + addr];
}

uint8_t CPU::peek(uint8_t addr) const
{
    uint8_t bank = m_registers[(size_t)RegisterNames::BNK] & 0x1F;
    return m_memory[bank * BANK_SIZE + addr];
}

uint8_t CPU::peek_db(uint8_t addr) const
{
    uint8_t bank = m_registers[(size_t)RegisterNames::RegE] & 0x1F;
    return m_memory[bank * BANK_SIZE + addr];
}

void CPU::setFlag(FlagNames flag)
{
    reg(RegisterNames::FLAGS) |= 1 << (uint8_t)flag;
}

void CPU::clearFlag(FlagNames flag)
{
    reg(RegisterNames::FLAGS) &= (~(1 << (uint8_t)flag));
}

uint8_t CPU::getFlag(FlagNames flag)
{
    return (reg(RegisterNames::FLAGS) >> (uint8_t)flag) & 0x01;
}

uint8_t CPU::fetch()
{
    uint8_t instruction = peek(reg(RegisterNames::PC));
    reg(RegisterNames::PC)++;
    return instruction;
}

void CPU::execute(uint8_t instruction)
{
    uint8_t high = instruction >> 4;
    uint8_t low = instruction & 0x0F;

    switch (high)
    {
    case 0x00:
    {
        // NOP
        break;
    }
    case 0x01:
    {
        // Load/Store
        handleLoad(low);
        break;
    }
    case 0x02:
    {
        // Arithmetic
        handleArithmetic(low);
        break;
    }
    case 0x03:
    {
        // Branching
        handleBranch(low);
        break;
    }
    // RESERVED
    case 0x0F:
    {
        handleSys(low);
        break;
    }

    default:
    {
        // Treat as HLT
        handleSys(0x0F);
        break;
    }
    }
}

void CPU::handleLoad(uint8_t variant)
{
    // TODO: Maybe make this per case to account for future additions having no operands?
    uint8_t operand = fetch();

    switch (variant)
    {
    case 0x00: // LDA imm
        reg(RegisterNames::Accumulator) = operand;
        break;
    case 0x01: // LDA reg
        if (operand > 0x04) handleSys(0x0F);
        reg(RegisterNames::Accumulator) = m_registers[operand];
        break;
    case 0x02: // LDA mem
        reg(RegisterNames::Accumulator) = peek_db(operand);
        break;
    case 0x03: // STA reg
        if (operand > 0x04) handleSys(0x0F);
        m_registers[operand] = reg(RegisterNames::Accumulator);
        break;
    case 0x04: // STA mem
        mem_db(operand) = reg(RegisterNames::Accumulator);
        break;
    }
}

void CPU::handleArithmetic(uint8_t variant)
{
    uint8_t operand = fetch();
    if (operand > 0x04) 
    {
        handleSys(0x0F);
        return;
    }

    uint8_t flagBitmask = 0;
    uint8_t lhs = reg(RegisterNames::Accumulator);
    uint8_t rhs = m_registers[operand];
    uint8_t result = 0;

    constexpr uint8_t add_flag = 0x80;
    constexpr uint8_t zero = 4;
    constexpr uint8_t carry = 2;
    constexpr uint8_t negative = 1;
    constexpr uint8_t overflow = 0;

    switch (variant)
    {
    case 0x00: // ADD reg
    {
        flagBitmask = add_flag | zero | carry | negative | overflow;
        result = lhs + rhs;
        break;
    }
    case 0x01: // SUB reg
    {
        flagBitmask = zero | carry | negative | overflow;
        result = lhs - rhs;
        break;
    }
    case 0x02: // SHL reg
    {
        flagBitmask = zero | negative;
        uint8_t count = rhs & 0x7;
        if (count == 0) break;
        result = lhs << (count - 1);
        if (result & 0x80) setFlag(FlagNames::Carry);
        else clearFlag(FlagNames::Carry);
        result <<= 1;
        break;
    }
    case 0x03: // SHR reg
    {
        flagBitmask = zero | negative;
        uint8_t count = rhs & 0x7;
        if (count == 0) break;
        result = lhs >> (count - 1);
        if (result & 0x01) setFlag(FlagNames::Carry);
        else clearFlag(FlagNames::Carry);
        result >>= 1;
        break;
    }
    case 0x04: // RTL reg
    {
        flagBitmask = zero | negative;
        uint8_t count = rhs & 0x7;
        if (count == 0) break;
        result = lhs;
        uint8_t bit = 0;
        for (int i = 0; i < count; i++)
        {
            bit = (result & 0x80) != 0;
            result <<= 1;
            result |= bit;
        }
        if (bit) setFlag(FlagNames::Carry);
        else clearFlag(FlagNames::Carry);
        break;
    }
    case 0x05: // RTR reg
    {
        flagBitmask = zero | negative;
        uint8_t count = rhs & 0x7;
        if (count == 0) break;
        result = lhs;
        uint8_t bit = 0;
        for (int i = 0; i < count; i++)
        {
            bit = (result & 0x01) != 0;
            result >>= 1;
            result |= (bit << 7);
        }
        if (bit) setFlag(FlagNames::Carry);
        else clearFlag(FlagNames::Carry);
        break;
    }
    case 0x06: // CMP reg
    {
        flagBitmask = zero | carry | negative | overflow;
        result = lhs - rhs;
        break;
    }
    case 0x07: // AND reg
    {
        flagBitmask = zero | negative;
        result = lhs & rhs;
        break;
    }
    case 0x08: // OR reg
    {
        flagBitmask = zero | negative;
        result = lhs | rhs;
        break;
    }
    case 0x09: // XOR reg
    {
        flagBitmask = zero | negative;
        result = lhs ^ rhs;
        break;
    }
    }

    if (variant != 0x06) // Don't update accumulator if CMP
        reg(RegisterNames::Accumulator) = result;

    updateFlags(flagBitmask, lhs, rhs, result);
}

void CPU::handleBranch(uint8_t variant)
{
    uint8_t addr = fetch();

    uint8_t jump = 0;

    switch (variant)
    {
    case 0x00: // JMP addr
    {
        jump = 1;
        break;
    }
    case 0x01: // JZ addr
    {
        jump = getFlag(FlagNames::Zero);
        break;
    }
    case 0x02: // JNZ addr
    {
        jump = !getFlag(FlagNames::Zero);
        break;
    }
    case 0x03: // JC addr
    {
        jump = getFlag(FlagNames::Carry);
        break;
    }
    case 0x04: // JNC addr
    {
        jump = !getFlag(FlagNames::Carry);
        break;
    }
    case 0x05: // JS addr
    {
        jump = getFlag(FlagNames::Negative);
        break;
    }
    case 0x06: // JNS addr
    {
        jump = !getFlag(FlagNames::Negative);
        break;
    }
    case 0x07: // JV addr
    {
        jump = getFlag(FlagNames::Overflow);
        break;
    }
    case 0x08: // JNV addr
    {
        jump = !getFlag(FlagNames::Overflow);
        break;
    }
    case 0x09: // JBA bank, imm
    {
        uint8_t bank = (addr & 0x1F);
        addr = fetch();
        reg(RegisterNames::BNK) = bank;
        jump = true;
        break;
    }
    case 0x0A: // JBA bank, reg
    {
        uint8_t bank = (addr & 0x1F);
        uint8_t jbreg = fetch();
        if (jbreg > 0x04)
        {
            handleSys(0x0F);
            return;
        }
        addr = m_registers[jbreg];
        reg(RegisterNames::BNK) = bank;
        jump = true;
        break;
    }
    }

    if (jump)
    {
        reg(RegisterNames::PC) = addr;
    }
}

void CPU::handleSys(uint8_t variant)
{
    switch (variant)
    {
    case 0x00: // HLT
    {
        m_running = 0;
        return;
    }
    case 0x01: // SLP imm
    {
        m_sleepTimer = fetch();
        break;
    }
    case 0x0F: // RST
    {
        reset();
        return;
    }
    }
}

void CPU::updateFlags(uint8_t mask, uint8_t lhs, uint8_t rhs, uint8_t result)
{
    // Zero
    if (mask & (uint8_t)FlagNames::Zero)
    {
        if (result == 0) setFlag(FlagNames::Zero);
        else clearFlag(FlagNames::Zero);
    }

    // Carry
    if (mask & (uint8_t)FlagNames::Carry)
    {
        // Add?
        if (mask & (uint8_t)FlagNames::SYS_FLAG_OP_ADD)
        {
            if ((uint16_t)lhs + (uint16_t)rhs > 0xFF) setFlag(FlagNames::Carry);
            else clearFlag(FlagNames::Carry);
        }
        else
        {
            // SUB/CMP = no borrow
            if (lhs >= rhs) setFlag(FlagNames::Carry);
            else clearFlag(FlagNames::Carry);
        }
    }

    // Negative
    if (mask & (uint8_t)FlagNames::Negative)
    {
        if (result & 0x80) setFlag(FlagNames::Negative);
        else clearFlag(FlagNames::Negative);
    }

    // Overflow
    if (mask & (uint8_t)FlagNames::Overflow)
    {
        bool overflow = ((lhs ^ result) & (rhs ^ result) & 0x80) != 0;
        if (overflow) setFlag(FlagNames::Overflow);
        else clearFlag(FlagNames::Overflow);
    }
}
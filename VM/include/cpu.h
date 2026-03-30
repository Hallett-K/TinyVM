#pragma once

#define BANK_SIZE 256
#define NUM_BANKS 32



enum class RegisterNames : uint8_t 
{
    Accumulator = 0,
    RegB, RegC, RegD, RegE,
    PC,
    BNK,
    FLAGS,
    NUM_REGISTERS
};

enum class FlagNames : uint8_t
{
    SYS_FLAG_OP_ADD = 0x80,
    Zero = 4,
    Carry = 2,
    Negative = 1,
    Overflow = 0
};

class CPU
{
public:
    CPU();
    ~CPU() = default;

    void LoadBytes(const std::vector<uint8_t>& bytes);
    void LoadFile(const std::string& path);

    void reset();
    void step();
    uint8_t IsRunning() const { return m_running; }

    void DebugRegisters()
    {
        printf("-- REG DUMP --\n");
        printf("[%02X:%02X]\n", reg(RegisterNames::BNK), reg(RegisterNames::PC));
        printf("Accumulator: %02X\n", reg(RegisterNames::Accumulator));
        printf("B: %02X\n", reg(RegisterNames::RegB));
        printf("C: %02X\n", reg(RegisterNames::RegC));
        printf("D: %02X\n", reg(RegisterNames::RegD));
        printf("E: %02X\n", reg(RegisterNames::RegE));
        printf("Flags: %02X\n", reg(RegisterNames::FLAGS));
    }

    void DebugMem(uint8_t bank, uint8_t addr)
    {
        printf("-- MEM DUMP --\n%02X:%02X:", bank, addr);
        for (int i = 0; i < 8; i++)
        {
            printf(" %02X", m_memory[(bank * BANK_SIZE) + addr + i]);
        }
        printf("\n");
    }
    
private:
    uint8_t m_registers[(size_t)RegisterNames::NUM_REGISTERS];
    uint8_t m_memory[BANK_SIZE * NUM_BANKS];
    uint8_t m_running = 1;
    uint8_t m_sleepTimer = 0;

private:
    // Accessor Helpers
    uint8_t& reg(RegisterNames r);
    uint8_t& mem(uint8_t addr);
    uint8_t& mem_db(uint8_t addr); // Uses E:addr instead of BNK:addr
    uint8_t peek(uint8_t addr) const;
    uint8_t peek_db(uint8_t addr) const; // Uses E:addr instead of BNK:addr

    // Register Helpers
    void setFlag(FlagNames flag);
    void clearFlag(FlagNames flag);
    uint8_t getFlag(FlagNames flag);

    // Fetch-Decode-Execute
    uint8_t fetch();
    void execute(uint8_t instruction);

    void handleLoad(uint8_t variant);
    void handleArithmetic(uint8_t variant);
    void handleBranch(uint8_t variant);
    void handleSys(uint8_t variant);

    void updateFlags(uint8_t mask, uint8_t lhs, uint8_t rhs, uint8_t result);
};
#include <iostream>
#include <fstream>
#include <string>
#include <unordered_map>
#include <iomanip>
#include <cstdint>

// Convert a register number (0–31) to its MIPS name
std::string regName(int n) {
    static std::string regs[32] = {
        "$zero", "$at", "$v0", "$v1", "$a0", "$a1", "$a2", "$a3",
        "$t0", "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7",
        "$s0", "$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7",
        "$t8", "$t9", "$k0", "$k1", "$gp", "$sp", "$fp", "$ra"
    };
    if (n >= 0 && n < 32) return regs[n];
    return "$?";
}

// Decode a single 32-bit instruction into text
std::string disassemble(uint32_t inst) {
    uint32_t op  = (inst >> 26) & 0x3F;
    uint32_t rs  = (inst >> 21) & 0x1F;
    uint32_t rt  = (inst >> 16) & 0x1F;
    uint32_t rd  = (inst >> 11) & 0x1F;
    uint32_t sh  = (inst >> 6)  & 0x1F;
    uint32_t fn  = inst & 0x3F;
    int16_t  imm = inst & 0xFFFF;
    uint32_t addr= inst & 0x03FFFFFF;

    char buf[128];

    if (inst == 0) return "nop";

    // R-type
    if (op == 0) {
        switch (fn) {
            case 0x20: sprintf(buf, "add %s, %s, %s", regName(rd).c_str(), regName(rs).c_str(), regName(rt).c_str()); break;
            case 0x22: sprintf(buf, "sub %s, %s, %s", regName(rd).c_str(), regName(rs).c_str(), regName(rt).c_str()); break;
            case 0x24: sprintf(buf, "and %s, %s, %s", regName(rd).c_str(), regName(rs).c_str(), regName(rt).c_str()); break;
            case 0x25: sprintf(buf, "or %s, %s, %s",  regName(rd).c_str(), regName(rs).c_str(), regName(rt).c_str()); break;
            case 0x2A: sprintf(buf, "slt %s, %s, %s", regName(rd).c_str(), regName(rs).c_str(), regName(rt).c_str()); break;
            case 0x08: sprintf(buf, "jr %s",          regName(rs).c_str()); break;
            case 0x00: sprintf(buf, "sll %s, %s, %d", regName(rd).c_str(), regName(rt).c_str(), sh); break;
            case 0x02: sprintf(buf, "srl %s, %s, %d", regName(rd).c_str(), regName(rt).c_str(), sh); break;
            default:   sprintf(buf, ".word 0x%08X", inst);
        }
    }
    // I-type
    else if (op == 0x08) sprintf(buf, "addi %s, %s, %d", regName(rt).c_str(), regName(rs).c_str(), imm);
    else if (op == 0x0F) sprintf(buf, "lui %s, 0x%04X",  regName(rt).c_str(), (uint16_t)imm);
    else if (op == 0x23) sprintf(buf, "lw %s, %d(%s)",   regName(rt).c_str(), imm, regName(rs).c_str());
    else if (op == 0x2B) sprintf(buf, "sw %s, %d(%s)",   regName(rt).c_str(), imm, regName(rs).c_str());
    else if (op == 0x04) sprintf(buf, "beq %s, %s, <branch>", regName(rs).c_str(), regName(rt).c_str());
    else if (op == 0x05) sprintf(buf, "bne %s, %s, <branch>", regName(rs).c_str(), regName(rt).c_str());
    // J-type
    else if (op == 0x02) sprintf(buf, "j 0x%08X",   addr << 2);
    else if (op == 0x03) sprintf(buf, "jal 0x%08X", addr << 2);
    else                 sprintf(buf, ".word 0x%08X", inst);

    return std::string(buf);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: disassemble <input.bin>\n";
        return 1;
    }

    std::ifstream file(argv[1], std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open " << argv[1] << "\n";
        return 1;
    }

    std::cout << "Disassembly of " << argv[1] << ":\n";
    uint32_t inst;
    int pc = 0;

    while (file.read(reinterpret_cast<char*>(&inst), sizeof(inst))) {
        uint32_t val = ((inst & 0xFF) << 24) |
                       ((inst & 0xFF00) << 8) |
                       ((inst & 0xFF0000) >> 8) |
                       ((inst & 0xFF000000) >> 24);

        std::string asmLine = disassemble(val);

        std::cout << std::hex << std::setw(8) << std::setfill('0') << pc
                  << ": 0x" << std::setw(8) << val << "  |  " << asmLine << "\n";

        pc += 4;
    }

    std::cout << "Disassembly complete!\n";
    return 0;
}

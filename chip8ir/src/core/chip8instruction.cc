/*
* chip8ir.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program; if not, write to the Free Software
* Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
* MA 02110-1301, USA.
*/

#include "core/chip8instruction.h"

#include <cassert>

#include <iomanip>
#include <algorithm>

struct OperandSpec
{
	enum class Type {  Addr, Reg, Imm, Nibble };

	Type type;
	uint8_t shift_by;
};

struct OpData
{
	std::string mnemonic;
	uint16_t base;
	uint16_t op_count;
	std::array<OperandSpec, 3> operands;
};

static const std::array<OpData, opcode_count> base =
{
	/* Opcode::NOP */		OpData{ "NOP",       0x0000, 0, {{ {}, {}, {} }} },
	/* Opcode::CLS */		OpData{ "CLS",       0x00E0, 0, {{ {}, {}, {} }} },
	/* Opcode::RET */		OpData{ "RET",       0x00EE, 0, {{ {}, {}, {} }} },
	/* Opcode::JP */		OpData{ "JP",        0x1000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
	/* Opcode::CALL */		OpData{ "CALL",      0x2000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
	/* Opcode::SE_IMM */	OpData{ "SE_IMM",    0x3000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
	/* Opcode::SNE_IMM */	OpData{ "SNE_IMM",   0x4000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
	/* Opcode::SE_REG */	OpData{ "SE_REG",    0x5000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::LD_IMM */	OpData{ "LD_IMM",    0x6000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
	/* Opcode::ADD_IMM */	OpData{ "ADD_IMM",   0x7000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
	/* Opcode::LD_REG */	OpData{ "LD_REG",    0x8000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::OR */		OpData{ "OR",        0x8001, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::AND */		OpData{ "AND",       0x8002, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::XOR */		OpData{ "XOR",       0x8003, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::ADD_REG */	OpData{ "ADD_REG",   0x8004, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::SUB */		OpData{ "SUB",       0x8005, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::SHR */		OpData{ "SHR",       0x8006, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::SUBN */		OpData{ "SUBN",      0x8007, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::SHL */		OpData{ "SHL",       0x800E, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::SNE_REG */	OpData{ "SNE_REG",   0x9000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
	/* Opcode::LD_I */		OpData{ "LD_I",      0xA000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
	/* Opcode::JP_V0 */		OpData{ "JP_V0",     0xB000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
	/* Opcode::RND */		OpData{ "RND",       0xC000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
	/* Opcode::DRW */		OpData{ "DRW",       0xD000, 3, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, { OperandSpec::Type::Nibble, 0 } }} },
	/* Opcode::SKP */		OpData{ "SKP",       0xE09E, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::SKNP */		OpData{ "SKNP",      0xE0A1, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::LD_DT */		OpData{ "LD_DT",     0xF015, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::LD_ST */		OpData{ "LD_ST",     0xF018, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::ST_KEY */	OpData{ "ST_KEY",    0xF00A, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::ST_DT */		OpData{ "ST_DT",     0xF007, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::ADD_I */		OpData{ "ADD_I",     0xF01E, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::LD_SPRITE */	OpData{ "LD_SPRITE", 0xF029, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::BCD */		OpData{ "BCD",       0xF033, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::ST_REGS */	OpData{ "ST_REGS",   0xF055, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
	/* Opcode::LD_REGS */	OpData{ "LD_REGS",   0xF065, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} }
};

bool operator==( const Operand& lhs, const Operand& rhs )
{
    if( lhs.index() != rhs.index() )
		return false;

    return std::visit( []( const auto& lhs, const auto& rhs ) -> bool
		{
			using L = std::decay_t<decltype(lhs)>;
			using R = std::decay_t<decltype(rhs)>;

			if constexpr (!std::is_same_v<L,R>)
				return false;
			else
				return lhs == rhs;
		}, lhs, rhs
	);
}

bool operator==(const Instruction& lhs, const Instruction& rhs)
{
    if( lhs.opcode_ != rhs.opcode_ )
        return false;

    if( lhs.operand_count_ != rhs.operand_count_ )
        return false;

    for( std::size_t i = 0; i < lhs.operand_count_; ++i )
		if( !(lhs.operands_[i] == rhs.operands_[i]) )
			return false;

    return true;
}

std::ostream& operator<<(std::ostream& os, const Operand& operand)
{
    std::visit( [&os]( const auto& operand )
	{
        using T = std::decay_t<decltype(operand)>;

		auto flags = os.flags();
		auto fill  = os.fill();

		if constexpr( std::is_same_v<T, Reg> )
			os << "V" << std::uppercase << std::hex << +operand.get_index();

		else if constexpr( std::is_same_v<T, Addr> )
			os << "0x" << std::uppercase << std::hex << std::setw(3) << std::setfill('0') << +operand.get_value();

		else if constexpr( std::is_same_v<T, Imm> )
			os << "#" << std::dec << +operand.get_value();

		else if constexpr( std::is_same_v<T, Nibble> )
			os << "0x" << std::uppercase << std::hex << +operand.get_value();

		os.fill(fill);
		os.flags(flags);

    }, operand);

    return os;
}

std::ostream& operator<<(std::ostream& os, const Instruction& instr)
{
    os << "Opcode: " << base.at(static_cast<std::size_t>(instr.opcode())).mnemonic;
    os << " Operands: [";

    bool first = true;
    for( const auto& operand : instr.operands() )
	{
		if(!first)
			os << ", ";
		else
			first = false;

        os << operand;
    }

    os << "]";

    return os;
}

uint16_t instruction_to_binary( const Instruction& inst )
{
	const auto& op_data = base.at(static_cast<std::size_t>(inst.opcode()));

	assert( inst.operands().size() == op_data.op_count );

	uint16_t result = op_data.base;

	for( std::size_t idx = 0; idx < op_data.op_count; ++idx ) {

		const auto shift = op_data.operands[idx].shift_by;

		switch( op_data.operands[idx].type ) {
		case OperandSpec::Type::Addr:
			result |= (std::get<Addr>(inst.operands()[idx]).get_value() << shift);
			break;
		case OperandSpec::Type::Reg:
			result |= (std::get<Reg>(inst.operands()[idx]).get_index() << shift );
			break;
		case OperandSpec::Type::Imm:
			result |= (std::get<Imm>(inst.operands()[idx]).get_value() << shift );
			break;
		case OperandSpec::Type::Nibble:
			result |= (std::get<Nibble>(inst.operands()[idx]).get_value() << shift );
			break;
		}
	}

	return result;
}

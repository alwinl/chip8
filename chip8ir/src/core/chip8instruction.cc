/*
 * chip8instruction.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

std::array<std::string, opcode_count> mnemonics = {
	"NOP", "CLS", "RET", "JP", "CALL", "SE_IMM",
	"SNE_IMM", "SE_REG", "LD_IMM", "ADD_IMM", "LD_REG", "OR", "AND",
	"XOR", "ADD_REG", "SUB", "SHR", "SUBN", "SHL", "SNE_REG", "LD_I",
	"JP_V0", "RND", "DRW", "SKP", "SKNP", "LD_DT",
	"LD_ST", "ST_KEY", "ST_DT", "ADD_I",
	"LD_SPRITE", "BCD", "ST_REGS", "LD_REGS"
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
    os << "Opcode: " << mnemonics[static_cast<int>(instr.opcode())];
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

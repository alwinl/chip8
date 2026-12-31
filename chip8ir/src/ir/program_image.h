/*
 * program_image.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <ostream>
#include <istream>

#include "chip8instruction.h"

struct IRCodeBlock
{
	uint16_t address;
	Instruction instruction;
};

struct IRDataBlock
{
	uint16_t address;
	std::vector<uint8_t> bytes;
};

using IRElement = std::variant<IRCodeBlock, IRDataBlock>;

using IRElements = std::vector<IRElement>;

class IRSymbolTable
{
public:
	bool define_label( std::string name, uint16_t address );

	std::string get_label( uint16_t address ) const;
	uint16_t get_address(const std::string& name) const;

	void read_symbols( std::istream& is, std::ostream& err_stream  );
	void write_symbols( std::ostream& os ) const;

private:
    std::unordered_map<uint16_t, std::string> address_label;
    std::unordered_map<std::string, uint16_t> label_address;

	friend bool operator==( const IRSymbolTable& lhs, const IRSymbolTable& rhs );
};


struct IRProgramImage
{
	std::string program_name;
    uint16_t origin = 0x200;
    IRElements elements;
	IRSymbolTable symbols;
};

bool operator==( const IRElements& lhs, const IRElements& rhs );
bool operator==( const IRSymbolTable& lhs, const IRSymbolTable& rhs );
bool operator==( const IRProgramImage& lhs, const IRProgramImage& rhs );

std::ostream& operator<<(std::ostream& os, const IRElements& ir);

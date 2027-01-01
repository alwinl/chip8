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

struct CodeElement
{
	uint16_t address;
	Instruction instruction;
};

struct DataElement
{
	uint16_t address;
	std::vector<uint8_t> bytes;
};

using ProgramElement = std::variant<CodeElement, DataElement>;

using ProgramElements = std::vector<ProgramElement>;

class SymbolTable
{
public:
	bool define_label( std::string name, uint16_t address );

	std::string label( uint16_t address ) const;
	uint16_t address(const std::string& name) const;

	std::vector<std::pair<uint16_t, std::string>> symbols() const;

private:
    std::unordered_map<uint16_t, std::string> address_label;
    std::unordered_map<std::string, uint16_t> label_address;

	friend bool operator==( const SymbolTable& lhs, const SymbolTable& rhs );
};

struct ProgramImage
{
	std::string program_name;
    uint16_t entry_point = 0x200;
    ProgramElements elements;
	SymbolTable symbols;
};

struct ExecutableImage
{
    std::string name;
    uint16_t load_address;
    uint16_t entry_point;
    std::vector<uint8_t> contents;
    SymbolTable symbols;
};

bool operator==( const ProgramElements& lhs, const ProgramElements& rhs );
bool operator==( const SymbolTable& lhs, const SymbolTable& rhs );
bool operator==( const ProgramImage& lhs, const ProgramImage& rhs );
bool operator==( const ExecutableImage& lhs, const ExecutableImage& rhs );

ExecutableImage encode( const ProgramImage& program_image );

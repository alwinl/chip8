/*
 * assembler_symbols.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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
#include <unordered_map>
#include <variant>

#include "ir/program_image.h"
#include "assembler/ast.h"

struct NumberSymbol
{
	uint32_t value;
};

struct RegisterSymbol
{
	uint32_t value;
};

using SymbolType = std::variant<NumberSymbol, RegisterSymbol>;

class ASMSymbols
{
public:
	void define_label( std::string name, uint16_t address );
	void define_constant( std::string name, SymbolType value );

	SymbolType get_value( const std::string& name ) const;

	const IRSymbolTable& build_table() const { return table; };

private:
	IRSymbolTable table;

	std::unordered_map<std::string, SymbolType> constants;
};

ASMSymbols collect_symbols( const ASTProgram& program );

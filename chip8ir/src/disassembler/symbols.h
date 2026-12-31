/*
 * symbols.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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
#include <vector>
#include <array>

#include "ir/program_image.h"

enum eSymbolKind { I_TARGET, SUBROUTINE, JUMP, COUNT };

class DASMSymbols
{
public:
	DASMSymbols( const IRSymbolTable* supplied_table )
	{
		if( supplied_table != nullptr )
			fixed_table = *supplied_table;
	}

	void define_label( eSymbolKind kind, uint16_t address );

	IRSymbolTable& build_table();

private:
	IRSymbolTable fixed_table;
	IRSymbolTable table;

	using ListArray = std::array<std::vector<uint16_t>, eSymbolKind::COUNT>;

	bool sorted = false;
	ListArray symbol_lists;

	void generate_new_table();
};

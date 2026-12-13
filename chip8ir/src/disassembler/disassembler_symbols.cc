/*
 * disassembler_symbols.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "disassembler/disassembler_symbols.h"

#include <algorithm>
#include <cassert>
#include <memory>

void DisassemblerSymbols::define_label( eSymbolKind kind, uint16_t address )
{
	symbol_lists[kind].push_back( address );

	sorted = false;
}

void DisassemblerSymbols::generate_new_table()
{
	static constexpr std::array<const char *,eSymbolKind::COUNT> prefixes{ "DATA", "FUNC", "LABEL" };

	for( auto& symbol_list : symbol_lists ) {
		std::sort( symbol_list.begin(), symbol_list.end() );
		symbol_list.erase( std::unique( symbol_list.begin(), symbol_list.end()), symbol_list.end() );
	}

	SymbolTable new_table;

	for( std::size_t kind = 0; kind < eSymbolKind::COUNT; ++ kind ) {

		std::size_t idx = 0;

		for( uint16_t address : symbol_lists[kind] ) {
			if( new_table.get_label( address ).empty() ) {
				std::string name = std::string( prefixes[kind] ) + 	std::to_string(idx);
				new_table.define_label( name, address );
				++idx;
			}
		}
	}

	table = new_table;

	sorted = true;
}

SymbolTable& DisassemblerSymbols::build_table()
{
	if( ! sorted)
		generate_new_table();

	return table;
}

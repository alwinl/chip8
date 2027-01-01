/*
 * symbols_serialiser.cc Copyright 2027 Alwin Leerling dna.leerling@gmail.com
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

#include "serialisers/symbols_serialiser.h"

#include <sstream>
#include <iomanip>

void symbols_reader( std::istream& is, std::ostream& err_stream, SymbolTable& symbols )
{
	std::string line;
	size_t line_no = 0;

	while( std::getline( is, line ) )
	{
		++line_no;

		if( line.empty() || line[0] == '#' )
			continue;

		uint16_t address {};
		std::string label;

		std::istringstream line_stream( line );

		line_stream >> std::hex >> address >> label;

		if( ! line_stream ) {
			err_stream << "Symbol parsing error on line " << line_no << '\n';
			continue;
		}

		if( ! symbols.define_label( label, address ) )
			err_stream << "Duplicate symbol on line " << line_no << '\n';

		std::string extra;
		if( line_stream >> extra && extra[0] != '#' )
			err_stream << "Warning: unexpected text on line " << line_no << '\n';
	}
}

void symbols_writer( std::ostream& os, const SymbolTable& table )
{
	std::vector<std::pair<uint16_t, std::string>> sorted(table.get_symbols());

	std::sort( sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; } );

	for (const auto& [address, name] : sorted ) {
        os << std::hex << std::uppercase
           << std::setw(4) << std::setfill('0') << address
           << " " << name << '\n';
    }
}

/*
 * symbol_table.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "program_image.h"

#include <iostream>
#include <iomanip>
#include <vector>
#include <utility>
#include <algorithm>
#include <sstream>

bool IRSymbolTable::define_label( std::string name, uint16_t address )
{
	if( label_address.find( name) != label_address.end() || address_label.find( address ) != address_label.end() )
		return false;

	address_label.insert( std::make_pair( address, name ));
	label_address.insert( std::make_pair( name, address ));

	return true;
}

std::string IRSymbolTable::get_label( uint16_t address ) const
{
	if( auto it = address_label.find( address); it != address_label.end() )
		return it->second;

	return "";
}

uint16_t IRSymbolTable::get_address(const std::string& name) const
{
	if( auto it = label_address.find( name ); it != label_address.end() )
		return it->second;

	return (uint16_t) -1;
}

void IRSymbolTable::read_symbols( std::istream& is, std::ostream& err_stream )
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

		if( ! define_label( label, address ) )
			err_stream << "Duplicate symbol on line " << line_no << '\n';

		std::string extra;
		if( line_stream >> extra && extra[0] != '#' )
			err_stream << "Warning: unexpected text on line " << line_no << '\n';
	}
}

void IRSymbolTable::write_symbols( std::ostream& os ) const
{
	std::vector<std::pair<uint16_t, std::string>> sorted(address_label.begin(), address_label.end());

	std::sort( sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; } );

	for (const auto& [address, name] : sorted) {
        os << std::hex << std::uppercase
           << std::setw(4) << std::setfill('0') << address
           << " " << name << '\n';
    }
}

bool operator==( const IRSymbolTable& lhs, const IRSymbolTable& rhs )
{

    // std::unordered_map<uint16_t, std::string> address_label;
    // std::unordered_map<std::string, uint16_t> label_address;
	return true;
}

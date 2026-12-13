/*
 * loader.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/loader.h"

#include <string>
#include <cassert>

namespace {

	bool strip_trailing_cr( std::string &line )
	{
		assert( !line.empty() && "strip_trailing_cr requires non-empty line" );

		if( line.back() == '\r' )
			line.pop_back();

		return line.empty();
	}

	bool strip_comments( std::string &line )
	{
		assert( !line.empty() && "strip_comments requires non-empty line" );

		const std::size_t comment_start = line.find_first_of(';');

		if( comment_start != std::string::npos )
			line = line.substr(0, comment_start);

		return line.empty();
	}

	bool strip_trailing_whitespace( std::string &line )
	{
		assert( !line.empty() && "strip_trailing_whitespace requires non-empty line" );

		std::size_t pos = line.length();

		while( (pos != 0) && (line[pos -1] == ' ' || line[pos -1] == '\t') )
			--pos;

		line.resize(pos);

		return line.empty();
	}
} // namespace

ASMSource load_assembly_source( std::istream& is )
{
	ASMSource source {};
	std::string line;
	std::size_t line_no = 0;

	while( std::getline( is, line ) ) {

		line_no++;

		if( line.empty() || strip_trailing_cr( line ) || strip_comments( line ) || strip_trailing_whitespace( line ) )
			continue;

		source.push_back( {line, line_no} );
	}

	return source;
}

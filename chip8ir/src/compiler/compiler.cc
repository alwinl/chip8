/*
 * compiler.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "compiler/compiler.h"

#include "compiler/chate.h"

namespace compiler
{
	ProgramImage build_program_image( std::istream& is, std::string program_name )
	{
		const ChateSource source = load_chate_source( is );
		const ChateTokens tokens = tokenise_chate_source( source );
		const ChateASTree ast    = parse_chate_tokens( tokens );

		// const ChateSymbols symbols = collect_symbols( ast );
		// const IRProgram int_rep = evaluate_chate_ast( ast, symbols );

		return { program_name, 0x200, ProgramElements {}, SymbolTable {} };
	};

} // namespace compiler

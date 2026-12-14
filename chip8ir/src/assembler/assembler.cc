/*
 * assembler.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/assembler.h"

#include "assembler/loader.h"
#include "assembler/tokeniser.h"
#include "assembler/parser.h"
#include "assembler/symbols.h"
#include "assembler/ir_generator.h"

namespace assembler
{
	IRBundle build_ir( std::istream& is, std::string program_name )
	{
		const ASMSource source = load_assembly_source( is );
		const ASMTokens tokens = tokenise_assembly( source );
		const ASTProgram program = parse_tokens(tokens);

		const ASMSymbols symbols = collect_symbols( program );
		const IRProgram int_rep = generate_ir( program, symbols );

		return { program_name, std::move(int_rep), std::make_unique<SymbolTable>( symbols.build_table() ) };
	}
} // namespace assembler

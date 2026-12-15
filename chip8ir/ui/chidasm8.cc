/*
 * chidasm8.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <iostream>
#include <fstream>

#include "ir/asm_emitter.h"
#include "ir/cfg_emitter.h"
#include "ir/ir_bundle.h"

#include "disassembler/cmdlineparser.h"
#include "disassembler/disassembler.h"

int main( int argc, char ** argv )
{
    try {
        disassembler::CmdLineParser args;

        if( !args.parse_args( argc, argv ) )
			return 1;

		IRSymbolTable table;

		if( !args.get_symbols_filename().empty() ) {
			std::ifstream is( args.get_symbols_filename() );
			table.read_symbols( is, std::cerr );
		}

		std::ifstream is( args.get_source_name(), std::ios::binary );
		const IRBundle bundle = disassembler::build_ir( is, args.get_output_name(), &table, args.get_origin() );

		std::ofstream os( args.get_output_name() );
		asm_emitter::emit( os, bundle, args.is_clean() ? asm_emitter::OutputMode::Assembly : asm_emitter::OutputMode::Listing );

		if( !args.get_uml_name().empty() ) {
			std::ofstream plantuml_file(args.get_uml_name());
			cfg_emitter::emit(plantuml_file, bundle.ir, cfg_emitter::OutputMode::PlantUML);
		}

		if( !args.get_dot_name().empty() ) {
			std::ofstream dot_file(args.get_dot_name());
			cfg_emitter::emit(dot_file, bundle.ir, cfg_emitter::OutputMode::Dot);
		}

		if( !args.get_symbols_filename().empty() ) {
			std::ofstream os( args.get_symbols_filename() );
			bundle.symbols.write_symbols( os );
		}

	}

	catch( const std::exception &e ) {
        std::cerr << e.what() << std::endl;
        return 2;
    }

	return 0;
}

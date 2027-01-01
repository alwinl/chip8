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

#include "core/program_image.h"

#include "serialisers/emitters.h"
#include "serialisers/symbols_serialiser.h"

#include "disassembler/cmdlineparser.h"
#include "disassembler/disassembler.h"

int main( int argc, char ** argv )
{
    try {
        disassembler::CmdLineParser args;

        if( !args.parse_args( argc, argv ) )
			return 1;

		SymbolTable table;

		if( !args.get_symbols_filename().empty() ) {
			std::ifstream symbol_file( args.get_symbols_filename() );
			symbols_reader( symbol_file, std::cerr, table );
		}

		std::ifstream bin_file( args.get_source_name(), std::ios::binary );
		const ProgramImage bundle = disassembler::build_ir( bin_file, args.get_output_name(), &table, args.get_origin() );

		std::ofstream out_file( args.get_output_name() );
		if( args.is_clean() )
			emit_assembly( out_file, bundle );
		else
			emit_listing( out_file, bundle );

		if( !args.get_uml_name().empty() ) {
			std::ofstream plantuml_file(args.get_uml_name());
			emit_plantuml( plantuml_file, bundle );
		}

		if( !args.get_dot_name().empty() ) {
			std::ofstream dot_file(args.get_dot_name());
			emit_dot( dot_file, bundle );
		}

		if( !args.get_symbols_filename().empty() ) {
			std::ofstream symbol_file( args.get_symbols_filename() );
			symbols_writer( symbol_file, bundle.symbols );
		}

	}

	catch( const std::exception &e ) {
        std::cerr << e.what() << std::endl;
        return 2;
    }

	return 0;
}

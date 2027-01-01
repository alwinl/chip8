/*
 * chasm8.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/cmdlineparser.h"
#include "assembler/assembler.h"

int main( int argc, char ** argv )
{
	try {
		assembler::CmdLineParser args;

		if( !args.parse_args( argc, argv ) )
			return 1;

		std::ifstream is( args.get_source_name() );
		ProgramImage image = assembler::build_program_image( is );
		image.program_name = args.get_source_name();

		std::ofstream os( args.get_binary_name(), std::ios::binary );
		emit_binary( os, image );

		if( !args.get_listing_name().empty() ) {
			std::ofstream listing_os( args.get_listing_name() );
			emit_listing( listing_os, image );
		}

		if( !args.get_symbols_name().empty() ) {
			std::ofstream symbols_os( args.get_symbols_name() );
			symbols_writer( symbols_os, image.symbols );
		}
	}

	catch( const std::exception &e ) {
		std::cerr << e.what() << std::endl;
        return 2;
	}

	return 0;
}

/*
 * int_programs.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <gtest/gtest.h>

#include <string>
#include <fstream>

#include "assembler/assembler.h"

#include "serialisers/emitters.h"
#include "serialisers/symbols_serialiser.h"

std::string resource_dir { "/home/alwin/Documents/Programming/CHIP8/resources/GAMES/SOURCES/" };

// TEST( IntAssembler, 15Puzzle )
// {
// 	std::ifstream is( resource_dir + "15PUZZLE.SRC" );
// 	const IRBundle bundle = assembler::build_program_image( is, "15PUZZLE.SRC" );

// 	std::ofstream os( "15PUZZLE.BIN", std::ios::binary );
// 	emit_binary( os, bundle );

// 	std::ofstream listing_os( "15PUZZLE.LST" );
// 	emit_listing( listing_os, bundle );

// 	std::ofstream symbols_os( "15PUZZLE.SYM" );
// 	bundle.symbols.write_symbols( symbols_os );
// }

// TEST( IntAssembler, Blinky )
// {
// 	std::ifstream is( resource_dir + "BLINKY.SRC" );
// 	const IRBundle bundle = assembler::build_program_image( is, "BLINKY.SRC" );

// 	std::ofstream os( "BLINKY.BIN", std::ios::binary );
// 	emit_binary( os, bundle );

// 	std::ofstream listing_os( "BLINKY.LST" );
// 	emit_listing( listing_os, bundle );

// 	std::ofstream symbols_os( "BLINKY.SYM" );
// 	bundle.symbols.write_symbols( symbols_os );
// }

TEST( IntAssembler, Maze )
{
	std::ifstream is( resource_dir + "MAZE.SRC" );
	ProgramImage program = assembler::build_program_image( is );
	program.program_name = "MAZE.SRC";

	std::ofstream os( "MAZE.BIN", std::ios::binary );
	emit_binary( os, program );

	std::ofstream listing_os( "MAZE.LST" );
	emit_listing( listing_os, program );

	std::ofstream symbols_os( "MAZE.SYM" );
	symbols_writer( symbols_os, program.symbols );
	// program.symbols.write_symbols( symbols_os );
}

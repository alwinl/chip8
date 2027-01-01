/*
 * cfg_emitter_test.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "core/program_image.h"

#include "serialisers/emitters.h"

#include <fstream>

TEST(UnitCFGEmitter, create_plantuml )
{
	ProgramImage bundle;

	bundle.entry_point = 0x200;

	// Add some instructions
	bundle.elements.emplace_back( CodeElement{0x200, Instruction::make_ld( Reg{0}, Imm{5} )} );
	bundle.elements.emplace_back( CodeElement{0x202, Instruction::make_skip_eq( Reg{0}, Imm{5} )} );
	bundle.elements.emplace_back( CodeElement{0x204, Instruction::make_jump( Addr{ 0x208} )} );
	bundle.elements.emplace_back( CodeElement{0x208, Instruction::make_ld( Reg{1}, Imm{1} )} );

	std::ofstream plantuml_file("cfg_plantuml.plantuml");

    emit_plantuml( plantuml_file, bundle );

    plantuml_file.close();
}

TEST(UnitCFGEmitter, create_dot )
{
	ProgramImage bundle;

	bundle.entry_point = 0x200;

	// Add some instructions
	bundle.elements.emplace_back( CodeElement{0x200, Instruction::make_ld( Reg{0}, Imm{5} )} );
	bundle.elements.emplace_back( CodeElement{0x202, Instruction::make_skip_eq( Reg{0}, Imm{5} )} );
	bundle.elements.emplace_back( CodeElement{0x204, Instruction::make_jump( Addr{ 0x208} )} );
	bundle.elements.emplace_back( CodeElement{0x208, Instruction::make_ld( Reg{1}, Imm{1} )} );

	std::ofstream dot_file("cfg_dot.dot");

    emit_dot( dot_file, bundle );

    dot_file.close();
}
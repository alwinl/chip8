/*
 * unit_translator.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/ast.h"
#include "assembler/symbols.h"
#include "assembler/assembler.h"
#include "assembler/translator.h"

#include "core/program_image.h"

#include <vector>
#include <utility>



TEST(UnitTranslator, all_opcodes)
{
	auto identifier = [](std::string name) { return ASTExpression{ ASTIdentifierExpr{std::move(name)}, 0 }; };
	auto reg        = [](uint32_t value)   { return ASTExpression{ ASTRegisterExpr{value}, 0 }; };
	auto number     = [](uint32_t value)   { return ASTExpression{ ASTNumberExpr{value}, 0 }; };

	auto make_1_operand_vector = []( ASTExpression expr1 )
	{
		std::vector<ASTExpression> operands;
		operands.emplace_back( std::move(expr1) );
		return operands;
	};

	auto make_2_operand_vector = []( ASTExpression expr1, ASTExpression expr2 )
	{
		std::vector<ASTExpression> operands;
		operands.emplace_back( std::move(expr1) );
		operands.emplace_back( std::move(expr2) );
		return operands;
	};

	auto make_3_operand_vector = []( ASTExpression expr1,  ASTExpression expr2, ASTExpression expr3  )
	{
		std::vector<ASTExpression> operands;
		operands.emplace_back( std::move(expr1) );
		operands.emplace_back( std::move(expr2) );
		operands.emplace_back( std::move(expr3) );
		return operands;
	};

	auto instruction = [](std::string mnemonic, std::vector<ASTExpression> operands)
		{ return ASTInstruction{ std::move(mnemonic), 0, std::move(operands) }; };

	std::vector< std::pair<ASTInstruction, std::string>> test_data;

	test_data.emplace_back( std::make_pair( instruction( "ADD",  make_2_operand_vector( reg(0x1), number(0xAA) ) ), "Opcode: ADD_IMM Operands: [V1, #170]" ) );
	test_data.emplace_back( std::make_pair( instruction( "ADD",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: ADD_REG Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "ADD",  make_2_operand_vector( identifier("I"), reg(0x1) ) ), "Opcode: ADD_I Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "AND",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: AND Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "CALL", make_1_operand_vector( number(0x200) ) ), "Opcode: CALL Operands: [0x200]" ) );
	test_data.emplace_back( std::make_pair( instruction( "CLS",  {} ), "Opcode: CLS Operands: []" ) );
	test_data.emplace_back( std::make_pair( instruction( "DRW",  make_3_operand_vector( reg(0x1), reg(0xA), number(0xC) ) ), "Opcode: DRW Operands: [V1, VA, 0xC]" ) );
	test_data.emplace_back( std::make_pair( instruction( "JP",   make_1_operand_vector( number(0x200) ) ), "Opcode: JP Operands: [0x200]" ) );
	test_data.emplace_back( std::make_pair( instruction( "JP",   make_2_operand_vector( reg(0x0), number(0x200) ) ), "Opcode: JP_V0 Operands: [0x200]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: LD_REG Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( reg(0x1), number(0xAA) ) ), "Opcode: LD_IMM Operands: [V1, #170]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( identifier("I"), number(0x200) ) ), "Opcode: LD_I Operands: [0x200]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( identifier("DT"), reg(0x1) ) ), "Opcode: LD_DT Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( identifier("ST"), reg(0x1) ) ), "Opcode: LD_ST Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( reg(0x1), identifier("K")  ) ), "Opcode: ST_KEY Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( reg(0x1), identifier("DT") ) ), "Opcode: ST_DT Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( identifier("F"), reg(0x1) ) ), "Opcode: LD_SPRITE Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( identifier("B"), reg(0x1) ) ), "Opcode: BCD Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( identifier("[I]"), reg(0x1) ) ), "Opcode: ST_REGS Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "LD",   make_2_operand_vector( reg(0x1), identifier("[I]") ) ), "Opcode: LD_REGS Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "OR",   make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: OR Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "RET",  {} ), "Opcode: RET Operands: []" ) );
	test_data.emplace_back( std::make_pair( instruction( "RND",  make_2_operand_vector( reg(0x1), number(0xAA) ) ), "Opcode: RND Operands: [V1, #170]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SE",   make_2_operand_vector( reg(0x1), number(0xAA) ) ), "Opcode: SE_IMM Operands: [V1, #170]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SE",   make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: SE_REG Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SHL",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: SHL Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SHR",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: SHR Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SKNP", make_1_operand_vector( reg(0x1) ) ), "Opcode: SKNP Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SKP",  make_1_operand_vector( reg(0x1) ) ), "Opcode: SKP Operands: [V1]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SNE",  make_2_operand_vector( reg(0x1), number(0xAA) ) ), "Opcode: SNE_IMM Operands: [V1, #170]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SNE",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: SNE_REG Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SUB",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: SUB Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "SUBN", make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: SUBN Operands: [V1, VA]" ) );
	test_data.emplace_back( std::make_pair( instruction( "XOR",  make_2_operand_vector( reg(0x1), reg(0xA) ) ), "Opcode: XOR Operands: [V1, VA]" ) );

	for( size_t i = 0; i< test_data.size(); ++i) {

		const ASMSymbols symbols;
		std::stringstream ss;
		ss << translate(test_data[i].first, symbols);
		EXPECT_EQ( ss.str(), test_data[i].second );

	}
}

TEST(UnitTranslator, referenced_register_is_recognised)
{
    ASMSymbols symbols;

	symbols.define_constant( "PLAYER_X", RegisterSymbol{5} );

    ASTInstruction inst;
    inst.mnemonic = "LD";
    inst.operands.emplace_back( ASTExpression{ ASTIdentifierExpr{"PLAYER_X"}, 0 } );
    inst.operands.emplace_back( ASTExpression{ ASTNumberExpr{42}, 0 } );

	std::stringstream ss;
	ss << translate(inst, symbols);
	EXPECT_EQ( ss.str(), "Opcode: LD_IMM Operands: [V5, #42]" );
}

TEST(UnitTranslator, LD_Immediate)
{
    const ASMSymbols symbols;
	std::stringstream ss;

	auto expect = [&](const ASTInstruction& inst, const char * text ) {
		ss.str("");
		ss << translate(inst, symbols);
		EXPECT_EQ(ss.str(), text);
	};

    ASTInstruction inst;
    inst.mnemonic = "LD";
    inst.operands.emplace_back( ASTExpression{ ASTRegisterExpr{1}, 0 } );
    inst.operands.emplace_back( ASTExpression{ ASTNumberExpr{42}, 0 } );

	expect( inst, "Opcode: LD_IMM Operands: [V1, #42]" );
	// EXPECT_NO_THROW({
	// 	const Instruction ir = translate(inst, symbols);
	// 	EXPECT_EQ(ir.opcode(), Opcode::LD_Imm);
	// });
}

TEST(UnitTranslator, ADD_Register)
{
    const ASMSymbols symbols;

    ASTInstruction inst;
    inst.mnemonic = "ADD";
    inst.operands.emplace_back( ASTExpression{ ASTRegisterExpr{ 1 }, 0 } );
    inst.operands.emplace_back( ASTExpression{ ASTRegisterExpr{2}, 0 } );

	EXPECT_NO_THROW({
		const Instruction ir = translate(inst, symbols);
		EXPECT_EQ(ir.opcode(), Opcode::ADD_REG);
	});
}

TEST(UnitTranslator, Jump)
{
    const ASMSymbols symbols;

    ASTInstruction inst;
    inst.mnemonic = "JP";
    inst.operands.emplace_back( ASTExpression{ ASTNumberExpr{0x300}, 0 } );

	EXPECT_NO_THROW({
		const Instruction ir = translate(inst, symbols);
		EXPECT_EQ(ir.opcode(), Opcode::JP);
	});
}

TEST(UnitTranslator, UnknownMnemonic)
{
    const ASMSymbols symbols;

    ASTInstruction inst;
    inst.mnemonic = "UNKNOWN";

    EXPECT_THROW( translate(inst, symbols), std::runtime_error );
}

TEST(UnitTranslator, InvalidRegister)
{
    const ASMSymbols symbols;

    ASTInstruction inst;
    inst.mnemonic = "OR";
    inst.operands.emplace_back( ASTExpression{ ASTRegisterExpr{99}, 0 } );
    inst.operands.emplace_back( ASTExpression{ ASTRegisterExpr{99}, 0 } );

    EXPECT_THROW( translate(inst, symbols), std::out_of_range );
}


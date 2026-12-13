/*
 * chemul8.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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
#include <array>
#include <cstdint>
#include <fstream>

#include <raylib.h>
#include <rlImGui.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_stdlib.h>

#include "emulator/cmdlineparser.h"
#include "emulator/chip8.h"

enum class Actions { NONE, EXIT, LOAD, GETFILE, RESET, STEP, RUN, PAUSE, ABOUT };

struct MenuData
{
	enum class Type { SUBMENU, ITEM, SEPARATOR };
	Type type;
	std::string label;
	std::string shortcut;
	Actions action;
};

std::vector<MenuData> menu_data = {
	{ MenuData::Type::SUBMENU, "File", "", Actions::NONE },
	{ MenuData::Type::ITEM, "Load Rom", "Ctrl+O", Actions::GETFILE },
	{ MenuData::Type::SEPARATOR, "", "", Actions::NONE },
	{ MenuData::Type::ITEM, "Exit", "", Actions::EXIT },
	{ MenuData::Type::SUBMENU, "Emulator", "", Actions::NONE },
	{ MenuData::Type::ITEM, "Reset", "", Actions::RESET },
	{ MenuData::Type::ITEM, "Pause", "", Actions::PAUSE },
	{ MenuData::Type::SUBMENU, "Help", "", Actions::NONE },
	{ MenuData::Type::ITEM, "About", "", Actions::ABOUT },
};


constexpr int CHIP8_WIDTH  = 64;
constexpr int CHIP8_HEIGHT = 32;
constexpr int CHIP8_PIXELS = CHIP8_WIDTH * CHIP8_HEIGHT;
constexpr int CHIP8_BUF_SIZE = CHIP8_PIXELS * 4;

using RgbaBuffer = std::array<uint8_t, CHIP8_BUF_SIZE>;


/**
 * @brief For testing only. Replaces the Chip8 framebuffer
 */
uint8_t test_buffer[64*32/8];

void init_test_buffer()
{
	uint8_t content = 0x55;

	for( std::size_t row = 0; row < 32; ++row ) {
		for( std::size_t col = 0; col < 64/8; ++col )
			test_buffer[row * 64/8 + col] = content;
		content = (content == 0x55) ? 0xAA : 0x55;
	}
}

/**
 * @brief Convert from the Chip8 1 bit packed framebuffer to our 32 bit RGBA buffer
 * @param framebuffer
 * @param rgba
 */
void convert_framebuffer( const uint8_t* framebuffer, RgbaBuffer& rgba)
{
    for (int y = 0; y < CHIP8_HEIGHT; ++y) {
        for (int x = 0; x < CHIP8_WIDTH; ++x) {

            const int pixel_index = y * CHIP8_WIDTH + x;

            const uint8_t packed = framebuffer[pixel_index / 8];

            const int bit = (pixel_index % 8);
            const bool on = (packed & (1u << bit)) != 0;

            const uint8_t colour = on ? 212 : 18;
            // const uint8_t colour = on ? 192 : 96;
            const int dst = pixel_index * 4;

            rgba[dst + 0] = 0; //colour; // Red
            rgba[dst + 1] = colour; // Green
            rgba[dst + 2] = 0; //colour; // Blue
            rgba[dst + 3] = 255;    // Alpha
        }
    }
}

std::string load_file( Chip8& device, std::string file_path )
{
	std::ifstream file( file_path, std::ios::binary | std::ios::ate );
    if (!file)
        return "Failed to open file: " + file_path;

	std::streamsize size = file.tellg();
    if( size < 0 )
        return "Failed to determine file size: " + file_path;

    file.seekg( 0, std::ios::beg );

	std::vector<uint8_t> buffer( static_cast<std::size_t>(size) );
    if( size > 0 && !file.read( reinterpret_cast<char*>(buffer.data()), size) )
        return "Failed to read file contents: " + file_path;

	device.set_program( buffer.data(), buffer.size() );

	return "Loaded " + file_path;
}


struct UIContext
{
	Chip8 device;
	Texture2D chip8_texture;
	RgbaBuffer rgba{};
	std::vector<Actions> action_list;

	std::string filename;
	Chip8::eQuirkType selected_quirk_type = Chip8::eQuirkType::CHIP8;
	bool load_program{ false };
	std::string load_result;

	bool running {false};
	bool step {false};

	// bool paint_message_box {};
	std::string message;

	uint16_t keys;
};

// void run_action( UIContext& ui_context, Actions action )
// {
// 	ui_context.action_list.emplace_back( action );
// }

void setup( UIContext& ui_context )
{
	init_test_buffer( );

    const Image image = GenImageColor( CHIP8_WIDTH, CHIP8_HEIGHT, BLACK );
    ui_context.chip8_texture = LoadTextureFromImage(image);
    UnloadImage(image);

    SetTextureFilter(ui_context.chip8_texture, TEXTURE_FILTER_POINT);
}

void update( UIContext& ui_context )
{
	for( const auto& action : ui_context.action_list )
	{
		switch( action )
		{
		case Actions::NONE:
			break;

		case Actions::EXIT:
			break;
		case Actions::GETFILE:
			ui_context.running = false;
			ui_context.load_program = true;
			break;
		case Actions::LOAD:
			ui_context.load_result = load_file( ui_context.device, ui_context.filename );
			break;
		case Actions::RESET:
			ui_context.running = false;
			ui_context.message = "Reset action to be implemented";
			break;
		case Actions::STEP:
			ui_context.step = true;
			break;
		case Actions::RUN:
			ui_context.running = true;
			break;
		case Actions::PAUSE:
			ui_context.running = false;
			break;
		case Actions::ABOUT:
			ui_context.message = "A Chip 8 emulator";
			break;
		default:
			break;
		}
	}

	ui_context.action_list.clear();
}

void render_message_box( UIContext& ui_context )
{
	if( ui_context.message.empty() )
		return;

    ImGui::OpenPopup("Chemul8");

    if( ImGui::BeginPopupModal("Chemul8", nullptr, ImGuiWindowFlags_AlwaysAutoResize) ) {

        ImGui::TextWrapped("%s", ui_context.message.c_str());
        ImGui::Spacing();

        if( ImGui::Button("OK", ImVec2(120, 0)) ) {

            ImGui::CloseCurrentPopup();
			ui_context.message.clear();
        }

        ImGui::EndPopup();
    }
}

void render_load_result_dialog( UIContext& ui_context )
{
	if( ui_context.load_result.empty() )
		return;

	ui_context.load_program = false;

	ImGui::OpenPopup("File load result");

	ImGui::SetNextWindowSize( {600, 100} );

	if (ImGui::BeginPopupModal("File load result", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
	{
		ImGui::TextWrapped("%s", ui_context.load_result.c_str());
		ImGui::Spacing();

		if (ImGui::Button("OK", ImVec2(120, 0))) {
			ImGui::CloseCurrentPopup();
			ui_context.load_result.clear();
		}

		ImGui::EndPopup();
	}
}

void render_file_select_dialog( UIContext& ui_context )
{
	if( !ui_context.load_program )
		return;

	ImGui::OpenPopup("Select File");

	if (ImGui::BeginPopupModal("Select File", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
	{

		ImGui::BeginChild( "FileName", ImVec2(400, 100), ImGuiChildFlags_Borders );

		ImGui::InputText( "Filename", &ui_context.filename );

		const char* combo_preview_value =
			(ui_context.selected_quirk_type == Chip8::eQuirkType::XOCHIP) ? "XOChip" :
			(ui_context.selected_quirk_type == Chip8::eQuirkType::SCHIP) ? "SChip" :
			"Chip8";

		if (ImGui::BeginCombo("Quirks", combo_preview_value, 0))
		{
			if (ImGui::Selectable( "Chip8", ui_context.selected_quirk_type == Chip8::eQuirkType::CHIP8) )
				ui_context.selected_quirk_type = Chip8::eQuirkType::CHIP8;

			if (ImGui::Selectable( "SChip", ui_context.selected_quirk_type == Chip8::eQuirkType::SCHIP) )
				ui_context.selected_quirk_type = Chip8::eQuirkType::SCHIP;

			if (ImGui::Selectable( "XOChip", ui_context.selected_quirk_type == Chip8::eQuirkType::XOCHIP) )
				ui_context.selected_quirk_type = Chip8::eQuirkType::XOCHIP;

			ImGui::EndCombo();
		}

		ImGui::EndChild();

		if (ImGui::Button("OK", ImVec2(120, 0))) {
			ImGui::CloseCurrentPopup();
			 ui_context.action_list.emplace_back( Actions::LOAD );
		}

		ImGui::EndPopup();
	}

}

void render_menu( UIContext& ui_context )
{
	if( !ImGui::BeginMainMenuBar() )
		return;

	bool render_submenu { false };

	for( const auto& menu_data_item : menu_data ) {
		switch( menu_data_item.type ) {
		case MenuData::Type::SUBMENU:
			if( render_submenu )
				ImGui::EndMenu();

			render_submenu = ImGui::BeginMenu( menu_data_item.label.c_str() );
			break;

		case MenuData::Type::ITEM:
			if( render_submenu )
				if( ImGui::MenuItem(menu_data_item.label.c_str(), menu_data_item.shortcut.c_str()) )
					ui_context.action_list.emplace_back( menu_data_item.action );
			break;

		case MenuData::Type::SEPARATOR:
			if( render_submenu )
				ImGui::Separator();
			break;
		}
	}

	if( render_submenu )
		ImGui::EndMenu();

	ImGui::EndMainMenuBar();
}

void render_chip8_display( UIContext& ui_context )
{
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 20));

    ImGui::Begin("CHIP-8 Display");

		ImVec2 available = ImGui::GetContentRegionAvail();

		float width  = available.x;
		float height = width / 2.0f;

		if( height > available.y + 50 ) {
			height = available.y + 50;
			width  = height * 2.0f;
		}


		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 5));

		if( ImGui::Button("Reset", ImVec2(50, 30)) ) ui_context.action_list.emplace_back( Actions::RESET );
		ImGui::SameLine();
		if( ImGui::Button("Step", ImVec2(50, 30)) ) ui_context.action_list.emplace_back( Actions::STEP );
		ImGui::SameLine();
		if( ! ui_context.running ) {
			if( ImGui::Button("Run", ImVec2(50, 30)) ) ui_context.action_list.emplace_back( Actions::RUN );
		} else {
			if( ImGui::Button("Halt", ImVec2(50, 30)) ) ui_context.action_list.emplace_back( Actions::PAUSE );
		}

		ImGui::PopStyleVar(2);

		if( width > 0 && height > 0 ) {
			// convert_framebuffer( test_buffer, ui_context.rgba );
			convert_framebuffer( ui_context.device.get_display_buffer(), ui_context.rgba );
			UpdateTexture( ui_context.chip8_texture, ui_context.rgba.data() );
			ImGui::Image( (ImTextureID)(intptr_t)ui_context.chip8_texture.id, ImVec2(width, height) );
		}

    ImGui::End();

	ImGui::PopStyleVar();
}

void render_control_panel( UIContext& ui_context )
{
	ImGui::Begin("Controls");

		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10, 10));


		ImGui::Dummy( ImVec2(200,25));

		static std::array<std::string,16> labels = {
			"1", "2", "3", "C",
			"4", "5", "6", "D",
			"7", "8", "9", "E",
			"A", "0", "B", "F",
		};

		float left_padding = (ImGui::GetWindowWidth() - 220.0) / 2.0;
		ImGui::Dummy( ImVec2(left_padding,200));
		ImGui::SameLine();
		ImGui::BeginChild( "KeypadFrame", ImVec2(200, 190), ImGuiChildFlags_Borders );

		for( int idx = 0; idx < 16; ++idx ) {

			char ch = *labels[idx].c_str();
			unsigned int shift_by = ( ch > '9' ) ? ch - 'A' + 10 : ch - '0';

			ImGui::Button(labels[idx].c_str(), ImVec2{40,40} );

			if (ImGui::IsItemActive())
				ui_context.keys |= (1 << shift_by);
			else
				ui_context.keys &= ~(1 << shift_by);

			if( (idx + 1) % 4 )
				ImGui::SameLine();
		}

		ImGui::EndChild();

		ImGui::PopStyleVar(2);

	ImGui::End();
}

void render_registers_panel( UIContext& ui_context )
{
	// uint8_t registers[16];


	ImGui::Begin("Registers");

		CPUState cpu_state = ui_context.device.get_cpu_state( );

		if( ImGui::BeginTable( "register_table", 4 ) ) {
			for( int i = 0; i < 16; ++i ) {
				ImGui::TableNextColumn();
				ImGui::Text( "V%X: 0x%02X", i, cpu_state.V[i] );
			}
			ImGui::EndTable();
		}

		ImGui::Dummy( ImVec2(200,10));

		static int selected = -1;

		std::vector<uint16_t> stack = ui_context.device.get_stack();

		if( ImGui::BeginListBox("##Stack", ImVec2(200, 100)) ) {

			for (int i = 0; i < stack.size(); ++i) {

				char label[32];
				snprintf( label, sizeof(label), "[%02X]  %04X", i, stack[i] );

				if( ImGui::Selectable(label, selected == i) )
					selected = i;
			}

			ImGui::EndListBox();
		}

		ImGui::SameLine();

		ImGui::Dummy( ImVec2(25,100));

		ImGui::SameLine();

		ImGui::BeginChild( "CPUExtras", ImVec2(200, 190), ImGuiChildFlags_None );
			ImGui::Text("PC: %04X", cpu_state.PC); ImGui::SameLine(); ImGui::Dummy( ImVec2(20,5)); ImGui::SameLine(); ImGui::Text("DT: %02X", cpu_state.DT);
			ImGui::Text("SP: %04X", cpu_state.SP); ImGui::SameLine(); ImGui::Dummy( ImVec2(20,5)); ImGui::SameLine(); ImGui::Text("ST: %02X", cpu_state.ST);
			ImGui::Text("I:  %04X", cpu_state.I);
		ImGui::EndChild();

		// for( auto& action : ui_context.action_list ) {
		// 	switch( action ) {
		// 	case Actions::NONE:  ImGui::Text("NONE");  break;
		// 	case Actions::EXIT:  ImGui::Text("EXIT");  break;
		// 	case Actions::LOAD:  ImGui::Text("LOAD");  break;
		// 	case Actions::RESET: ImGui::Text("RESET"); break;
		// 	case Actions::STEP:  ImGui::Text("STEP");  break;
		// 	case Actions::RUN:   ImGui::Text("RUN");   break;
		// 	case Actions::PAUSE: ImGui::Text("PAUSE"); break;
		// 	case Actions::ABOUT: ImGui::Text("ABOUT"); break;
		// 	}
		// }

	ImGui::End();

}

void render_disassembly_panel( UIContext& ui_context )
{
	ImGui::Begin("Disassembly");

		ImGui::Text("Disassembly will go here");

	ImGui::End();
}


void render_ui( UIContext& ui_context )
{
	BeginDrawing();

	ClearBackground(BLACK);

	rlImGuiBegin();

	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGuiWindowFlags host_flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoDocking;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGui::Begin("Chemul8DockHost", nullptr, host_flags);

    ImGui::PopStyleVar(3);

    ImGuiID dockspace_id = ImGui::GetID("Chemul8Dockspace");

	if( ImGui::DockBuilderGetNode( dockspace_id) == nullptr ) {

        ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

		ImGuiID top_id;
		ImGuiID bottom_id;
		ImGuiID controls_id = 0;
		ImGuiID register_id = 0;
		ImGuiID disassembly_id = 0;
		ImGuiID chip8_id = 0;

        ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Up, 0.50f, &top_id, &bottom_id);
        ImGui::DockBuilderSplitNode(top_id, ImGuiDir_Left, 0.65f, &chip8_id, &controls_id);
        ImGui::DockBuilderSplitNode(bottom_id, ImGuiDir_Left, 0.50f, &register_id, &disassembly_id);

		ImGui::DockBuilderDockWindow( "Controls", controls_id );
		ImGui::DockBuilderDockWindow( "Registers", register_id );
		ImGui::DockBuilderDockWindow( "Disassembly", disassembly_id );
		ImGui::DockBuilderDockWindow( "CHIP-8 Display", chip8_id );

        ImGui::DockBuilderFinish(dockspace_id);
	}

    ImGui::DockSpace( dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None );

	render_message_box( ui_context );
	render_load_result_dialog( ui_context );
	render_file_select_dialog( ui_context );

    ImGui::End();

	render_menu( ui_context );
	render_chip8_display( ui_context );
	render_control_panel( ui_context );
	render_registers_panel( ui_context );
	render_disassembly_panel( ui_context );

	rlImGuiEnd();

	EndDrawing();
}

int main(int argc, char** argv)
{
	auto last_time = std::chrono::steady_clock::now();

	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
	InitWindow(1200, 800, "Chemul8");
	// SetTargetFPS(60);
	rlImGuiSetup(true);

	// Enable docking before creating the dockspace.
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	UIContext ui_context;

	setup( ui_context );

	while (!WindowShouldClose())
	{
		update( ui_context );

		bool interrupt = ( std::chrono::duration<double, std::milli>( std::chrono::steady_clock::now() - last_time ).count() > 16 );

		ui_context.device.set_interrupt( interrupt );

		if( interrupt ) {
			last_time = std::chrono::steady_clock::now();

			ui_context.device.decrease_timers();

			render_ui( ui_context );
		}

		if( ui_context.running || ui_context.step ) {
			ui_context.device.clock_tick();
			ui_context.step = false;
		}
	}

	rlImGuiShutdown();
	CloseWindow();

	return 0;
}

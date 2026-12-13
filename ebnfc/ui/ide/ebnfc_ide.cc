/*
 * ebnfc_ide.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <raylib.h>
#include <rlImGui.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_stdlib.h>

#include "ebnf_generator.h"
#include "ebnf_graph.h"
#include "ebnf_parser.h"
#include "ebnf_transformer.h"
#include "ebnf_tokeniser.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>
#include <unordered_map>
#include <vector>

#ifndef EBNFC_DOCUMENT_ROOT
#define EBNFC_DOCUMENT_ROOT "doc"
#endif

namespace
{

namespace fs = std::filesystem;

enum class BuildAction
{
    TOKENS,
    PARSE,
    JSON,
    DOT,
    GRAPH,
    AST_HEADER,
    TRANSFORM
};

struct GraphNode
{
    std::string name;
    std::vector<std::string> edges;
};

struct IdeState
{
    fs::path document_root = EBNFC_DOCUMENT_ROOT;
    fs::path current_file;
    fs::path pending_file;
    std::string source;
    std::string saved_source;
    std::string path_input;
    std::string save_as_path;
    std::string output;
    std::string status = "Ready";
    std::vector<GraphNode> graph_nodes;
    bool status_is_error = false;
    bool show_save_as = false;
    bool request_path_focus = false;
    bool pending_open_confirmation = false;
    int requested_output_tab = -1;
};

std::string display_name(const fs::path& path)
{
    return path.filename().empty() ? path.string() : path.filename().string();
}

bool is_grammar_file(const fs::path& path)
{
    const std::string extension = path.extension().string();
    return extension == ".bnf" || extension == ".ebnf";
}

void set_status(IdeState& state, std::string message, bool is_error = false)
{
    state.status = std::move(message);
    state.status_is_error = is_error;
}

void open_file(IdeState& state, const fs::path& path)
{
    std::ifstream input(path);
    if (!input) {
        set_status(state, "Could not open " + path.string(), true);
        return;
    }

    std::ostringstream contents;
    contents << input.rdbuf();
    if (input.bad()) {
        set_status(state, "Could not read " + path.string(), true);
        return;
    }

    state.current_file = path;
    state.path_input = path.string();
    state.source = contents.str();
    state.saved_source = state.source;
    state.output.clear();
    state.graph_nodes.clear();
    state.requested_output_tab = -1;

    set_status(state, "Opened " + path.string());
}

bool save_file(IdeState& state, const fs::path& requested_path)
{
    if (requested_path.empty()) {
        set_status(state, "Enter a file path before saving.", true);
        return false;
    }

    std::ofstream output(requested_path);
    if (!output) {
        set_status(state, "Could not write " + requested_path.string(), true);
        return false;
    }

    output << state.source;
    if (!output) {
        set_status(state, "Could not finish writing " + requested_path.string(), true);
        return false;
    }

    state.current_file = requested_path;
    state.path_input = requested_path.string();
    state.saved_source = state.source;

    set_status(state, "Saved " + requested_path.string());
    return true;
}

void request_open(IdeState& state, const fs::path& path)
{
    if (path.empty()) {
        set_status(state, "Enter a grammar file path first.", true);
        return;
    }

    if (path == state.current_file)
        return;

    if (state.source == state.saved_source) {
        open_file(state, path);
        return;
    }

    state.pending_file = path;
    state.pending_open_confirmation = true;
}

SyntaxTree parse_source(const std::string& source)
{
    return Parser(source).parse_all();
}

void update_graph(IdeState& state, const SyntaxTree& grammar)
{
    Graph graph;
    GraphBuilderVisitor visitor(graph);
    grammar.accept(visitor);

    state.graph_nodes.clear();
    state.graph_nodes.reserve(graph.size());

    for (const auto& [name, data] : graph) {
        GraphNode node;
        node.name = name;
        node.edges.assign(data.edges.begin(), data.edges.end());
        std::sort(node.edges.begin(), node.edges.end());
        state.graph_nodes.push_back(std::move(node));
    }

    std::sort(state.graph_nodes.begin(), state.graph_nodes.end(),
        [](const GraphNode& lhs, const GraphNode& rhs) { return lhs.name < rhs.name; });
}

void run_action(IdeState& state, BuildAction action)
{
    try {
        std::ostringstream result;

        switch (action) {
        case BuildAction::TOKENS:
			{
				const Tokens tokens = Tokeniser(state.source).tokenise_all();
				for (const Token& token : tokens)
					result << token << '\n';
				state.output = result.str();
				state.requested_output_tab = 0;
				set_status(state, "Tokenized " + std::to_string(tokens.size()) + " tokens.");
			}
            break;
        case BuildAction::PARSE:
			{
				const SyntaxTree grammar = parse_source(state.source);
				result << "Grammar parsed successfully.\n"
					<< grammar.rules.size() << " rules found.";
				state.output = result.str();
				state.requested_output_tab = 0;
				update_graph(state, grammar);
				set_status(state, "Parse succeeded: " + std::to_string(grammar.rules.size()) + " rules.");
			}
            break;
        case BuildAction::JSON:
			{
				SyntaxTree grammar = parse_source(state.source);
				Generator(grammar).create_grammar_file(result);
				state.output = result.str();
				state.requested_output_tab = 0;
				update_graph(state, grammar);
				set_status(state, "Generated grammar JSON.");
			}
            break;
        case BuildAction::DOT:
			{
				SyntaxTree grammar = parse_source(state.source);
				Generator(grammar).create_dot_source(result);
				state.output = result.str();
				state.requested_output_tab = 0;
				update_graph(state, grammar);
				set_status(state, "Generated DOT source.");
			}
            break;
        case BuildAction::GRAPH:
			{
				SyntaxTree grammar = parse_source(state.source);
				Generator(grammar).stream_graph(result);
				state.output = result.str();
				state.requested_output_tab = 1;
				update_graph(state, grammar);
				set_status(state, "Built grammar reference graph.");
			}
			break;
        case BuildAction::AST_HEADER:
			{
				SyntaxTree grammar = parse_source(state.source);
				Generator(grammar).create_ast_header(result, "ebnf_tokeniser.h");
				state.output = result.str();
				state.requested_output_tab = 0;
				update_graph(state, grammar);
				set_status(state, "Generated AST header.");
			}
			break;
        case BuildAction::TRANSFORM:
			{
				const SyntaxTree grammar = parse_source(state.source);
				Transformer transformer(grammar);
				transformer.transform_all();
				transformer.print_all_cycles(result);
				result << "\nTransformer output:\n--------------------\n" << transformer << '\n';
				state.output = result.str();
				state.requested_output_tab = 0;
				update_graph(state, grammar);
				set_status(state, "Transformed grammar.");
			}
			break;
        }

        // state.requested_output_tab = action == BuildAction::GRAPH ? 1 : 0;

    } catch (const std::exception& error) {
        state.output = error.what();
        state.requested_output_tab = 0;
        set_status(state, "Build failed.", true);
    }
}

void draw_menu_bar(IdeState& state)
{
    if (!ImGui::BeginMainMenuBar())
        return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Open...", "Ctrl+O"))
            state.request_path_focus = true;
        if (ImGui::MenuItem("Save", "Ctrl+S")) {
            if (state.current_file.empty())
                state.show_save_as = true;
            else
                save_file(state, state.current_file);
        }
        if (ImGui::MenuItem("Save As..."))
            state.show_save_as = true;
        ImGui::Separator();
        if (ImGui::MenuItem("Exit"))
            CloseWindow();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Build")) {
        if (ImGui::MenuItem("Tokenize"))
            run_action(state, BuildAction::TOKENS);
        if (ImGui::MenuItem("Parse / Validate"))
            run_action(state, BuildAction::PARSE);
        ImGui::Separator();
        if (ImGui::MenuItem("Generate JSON"))
            run_action(state, BuildAction::JSON);
        if (ImGui::MenuItem("Generate DOT"))
            run_action(state, BuildAction::DOT);
        if (ImGui::MenuItem("Build Graph"))
            run_action(state, BuildAction::GRAPH);
        if (ImGui::MenuItem("Generate AST Header"))
            run_action(state, BuildAction::AST_HEADER);
        if (ImGui::MenuItem("Transform Grammar"))
            run_action(state, BuildAction::TRANSFORM);
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        ImGui::TextUnformatted("ebnfc IDE");
        ImGui::TextUnformatted("Grammar editor and compiler tools");
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void draw_file_toolbar(IdeState& state)
{
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 6.0f));
    ImGui::Begin("File");
    ImGui::SetNextItemWidth(-184.0f);
    if (state.request_path_focus) {
        ImGui::SetKeyboardFocusHere();
        state.request_path_focus = false;
    }
    const bool enter_pressed = ImGui::InputTextWithHint("##path",
        "Open a .bnf or .ebnf file...", &state.path_input, ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::SameLine();
    const bool open_clicked = ImGui::Button("Open");
    if (enter_pressed || open_clicked)
        request_open(state, state.path_input);
    ImGui::SameLine();
    if (ImGui::Button("Save")) {
        if (state.current_file.empty())
            state.show_save_as = true;
        else
            save_file(state, state.current_file);
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void draw_document_entry(IdeState& state, const fs::directory_entry& entry)
{
    std::error_code error;
    if (entry.is_directory(error)) {
        const std::string label = display_name(entry.path());
        if (ImGui::TreeNodeEx(label.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth)) {
            std::vector<fs::directory_entry> children;
            fs::directory_iterator iterator(entry.path(), error);
            const fs::directory_iterator end;
            for (; !error && iterator != end; iterator.increment(error))
                children.push_back(*iterator);

            std::sort(children.begin(), children.end(), [](const auto& lhs, const auto& rhs) {
                std::error_code lhs_error;
                std::error_code rhs_error;
                const bool lhs_directory = lhs.is_directory(lhs_error);
                const bool rhs_directory = rhs.is_directory(rhs_error);
                if (lhs_directory != rhs_directory)
                    return lhs_directory > rhs_directory;
                return lhs.path().filename().string() < rhs.path().filename().string();
            });
            for (const auto& child : children)
                draw_document_entry(state, child);
            if (error)
                ImGui::TextDisabled("Could not read this folder.");
            ImGui::TreePop();
        }
        return;
    }

    if (error || !entry.is_regular_file(error) || !is_grammar_file(entry.path()))
        return;

    const bool is_current = state.current_file == entry.path();
    const std::string label = display_name(entry.path());
    if (ImGui::Selectable(label.c_str(), is_current))
        request_open(state, entry.path());
}

void draw_documents_panel(IdeState& state)
{
    ImGui::Begin("Documents");
    ImGui::Separator();
    ImGui::TextWrapped("%s", state.document_root.string().c_str());
    ImGui::Spacing();

    std::error_code error;
    fs::directory_iterator iterator(state.document_root, error);
    const fs::directory_iterator end;
    std::vector<fs::directory_entry> entries;
    for (; !error && iterator != end; iterator.increment(error))
        entries.push_back(*iterator);

    std::sort(entries.begin(), entries.end(), [](const auto& lhs, const auto& rhs) {
        std::error_code lhs_error;
        std::error_code rhs_error;
        const bool lhs_directory = lhs.is_directory(lhs_error);
        const bool rhs_directory = rhs.is_directory(rhs_error);
        if (lhs_directory != rhs_directory)
            return lhs_directory > rhs_directory;
        return lhs.path().filename().string() < rhs.path().filename().string();
    });

    for (const auto& entry : entries)
        draw_document_entry(state, entry);
    if (error)
        ImGui::TextDisabled("Could not read the documents folder.");
    ImGui::End();
}

void draw_editor_panel(IdeState& state)
{
    ImGui::Begin("Grammar Source");

    if( state.source != state.saved_source )
        ImGui::TextColored(ImVec4(0.95f, 0.65f, 0.25f, 1.0f), "modified");
    else if( !state.current_file.empty() )
        ImGui::TextDisabled("%s", display_name(state.current_file).c_str());

    ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
    ImGui::InputTextMultiline("##grammar-source", &state.source, ImGui::GetContentRegionAvail(), ImGuiInputTextFlags_AllowTabInput);
    ImGui::PopFont();
    ImGui::End();
}

void draw_graph_panel(IdeState& state)
{
    if( state.graph_nodes.empty() ) {
        ImGui::TextDisabled("Choose Build > Parse / Validate or Build Graph to inspect rule references.");
        return;
    }

    ImGui::TextDisabled("%zu grammar rules", state.graph_nodes.size());
    ImGui::Separator();
    ImGui::BeginChild("GraphCanvas", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

    const float available_width = std::max(ImGui::GetContentRegionAvail().x, 240.0f);
    const int columns = std::max(1, static_cast<int>(available_width / 210.0f));
    const float gap = 18.0f;
    const float node_width = (available_width - gap * static_cast<float>(columns - 1)) / static_cast<float>(columns);
    const float node_height = 54.0f;
    const float row_height = 82.0f;
    const int rows = static_cast<int>((state.graph_nodes.size() + columns - 1) / columns);
    const ImVec2 canvas_size(available_width, std::max(100.0f, rows * row_height));
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    std::unordered_map<std::string, ImVec2> centers;
    centers.reserve( state.graph_nodes.size() );

    for( std::size_t i = 0; i < state.graph_nodes.size(); ++i ) {

        const int row = static_cast<int>(i) / columns;
        const int column = static_cast<int>(i) % columns;
        const ImVec2 top_left( origin.x + column * (node_width + gap), origin.y + row * row_height );

        centers.emplace( state.graph_nodes[i].name, ImVec2(top_left.x + node_width * 0.5f, top_left.y + node_height * 0.5f) );
    }

    draw_list->PushClipRect( origin, ImVec2(origin.x + canvas_size.x, origin.y + canvas_size.y), true );

    for( const GraphNode& node : state.graph_nodes ) {

        const ImVec2 from = centers.at(node.name);

        for( const std::string& edge : node.edges ) {

            const auto destination = centers.find(edge);
            if( destination == centers.end() )
                continue;

            const ImVec2 to = destination->second;
            draw_list->AddLine(from, to, IM_COL32(77, 146, 164, 125), 1.5f);
            const float dx = to.x - from.x;
            const float dy = to.y - from.y;
            const float length = std::sqrt(dx * dx + dy * dy);
            if (length > 1.0f) {
                const ImVec2 tip(to.x - dx / length * 30.0f, to.y - dy / length * 30.0f);
                const ImVec2 normal(-dy / length * 4.0f, dx / length * 4.0f);
                draw_list->AddTriangleFilled(tip,
                    ImVec2(tip.x - dx / length * 9.0f + normal.x,
                        tip.y - dy / length * 9.0f + normal.y),
                    ImVec2(tip.x - dx / length * 9.0f - normal.x,
                        tip.y - dy / length * 9.0f - normal.y),
                    IM_COL32(77, 146, 164, 190));
            }
        }
    }

    for( std::size_t i = 0; i < state.graph_nodes.size(); ++i ) {
        const int row = static_cast<int>(i) / columns;
        const int column = static_cast<int>(i) % columns;
        const ImVec2 top_left(origin.x + column * (node_width + gap),
            origin.y + row * row_height);
        const ImVec2 bottom_right(top_left.x + node_width, top_left.y + node_height);
        const ImU32 fill = IM_COL32(35, 44, 58, 255);
        draw_list->AddRectFilled(top_left, bottom_right, fill, 6.0f);
        draw_list->AddRect(top_left, bottom_right, IM_COL32(73, 91, 112, 255), 6.0f);
        draw_list->AddRectFilled(top_left, ImVec2(top_left.x + 4.0f, bottom_right.y),
            IM_COL32(87, 190, 173, 255), 6.0f, ImDrawFlags_RoundCornersLeft);
        const std::string& name = state.graph_nodes[i].name;
        draw_list->AddText(ImVec2(top_left.x + 12.0f, top_left.y + 10.0f),
            IM_COL32(222, 230, 239, 255), name.c_str());
        draw_list->AddText(ImVec2(top_left.x + 12.0f, top_left.y + 31.0f),
            IM_COL32(132, 151, 174, 255),
            (std::to_string(state.graph_nodes[i].edges.size()) + " references").c_str());
    }
    draw_list->PopClipRect();
    ImGui::Dummy(canvas_size);
    ImGui::EndChild();
}

void draw_output_panel(IdeState& state)
{
    ImGui::Begin("Inspector");
    if (ImGui::BeginTabBar("InspectorTabs")) {
        if (ImGui::BeginTabItem("Graph", nullptr,
                state.requested_output_tab == 1 ? ImGuiTabItemFlags_SetSelected : 0)) {
            draw_graph_panel(state);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Output", nullptr,
                state.requested_output_tab == 0 ? ImGuiTabItemFlags_SetSelected : 0)) {
            ImGui::BeginChild("GeneratedOutput", ImVec2(0, 0), false,
                ImGuiWindowFlags_HorizontalScrollbar);
            ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[0]);
            ImGui::TextUnformatted(state.output.empty() ? "Build output will appear here."
                : state.output.c_str());
            ImGui::PopFont();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        state.requested_output_tab = -1;
        ImGui::EndTabBar();
    }
    ImGui::End();
}

void draw_status_bar(const IdeState& state)
{
    ImGui::Begin("Build Status");
    const ImVec4 color = state.status_is_error
        ? ImVec4(0.96f, 0.42f, 0.38f, 1.0f)
        : ImVec4(0.55f, 0.78f, 0.69f, 1.0f);
    ImGui::TextColored(color, "%s", state.status.c_str());
    ImGui::End();
}

void draw_save_as_dialog(IdeState& state)
{
    if (state.show_save_as) {
        if (state.save_as_path.empty())
            state.save_as_path = state.current_file.empty() ? state.path_input : state.current_file.string();
        ImGui::OpenPopup("Save Grammar As");
        state.show_save_as = false;
    }

    if (ImGui::BeginPopupModal("Save Grammar As", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted("Choose a path for the grammar file.");
        ImGui::SetNextItemWidth(460.0f);
        ImGui::InputText("##save-as-path", &state.save_as_path);
        if (ImGui::Button("Save", ImVec2(120, 0))) {
            if (save_file(state, state.save_as_path)) {
                state.save_as_path.clear();
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) {
            state.save_as_path.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void draw_open_confirmation(IdeState& state)
{
    if (state.pending_open_confirmation) {
        ImGui::OpenPopup("Open Grammar");
        state.pending_open_confirmation = false;
    }

    if (!ImGui::BeginPopupModal("Open Grammar", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::TextWrapped("The current grammar has unsaved changes. Save before opening another file?");
    ImGui::Spacing();
    if (!state.current_file.empty()) {
        if (ImGui::Button("Save and Open", ImVec2(145, 0))) {
            if (save_file(state, state.current_file)) {
                const fs::path path = state.pending_file;
                open_file(state, path);
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
    }
    if (ImGui::Button("Discard and Open", ImVec2(145, 0))) {
        const fs::path path = state.pending_file;
        open_file(state, path);
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(100, 0))) {
        state.pending_file.clear();
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void draw_workspace(IdeState& state)
{
    draw_menu_bar(state);

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGui::SetNextWindowViewport(viewport->ID);

    const ImGuiWindowFlags host_flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoDocking;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("ebnfc IDE DockHost", nullptr, host_flags);
    ImGui::PopStyleVar(3);

    const ImGuiID dockspace_id = ImGui::GetID("ebnfc IDE Dockspace");
    if (ImGui::DockBuilderGetNode(dockspace_id) == nullptr) {
        ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

        ImGuiID file_id = 0;
        ImGuiID remaining_id = 0;
        ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Up, 0.09f, &file_id, &remaining_id);

        ImGuiID status_id = 0;
        ImGuiID content_id = 0;
        ImGui::DockBuilderSplitNode(remaining_id, ImGuiDir_Down, 0.06f, &status_id, &content_id);

        ImGuiID inspector_id = 0;
        ImGuiID editing_id = 0;
        ImGui::DockBuilderSplitNode(content_id, ImGuiDir_Right, 0.31f, &inspector_id, &editing_id);

        ImGuiID documents_id = 0;
        ImGuiID source_id = 0;
        ImGui::DockBuilderSplitNode(editing_id, ImGuiDir_Left, 0.23f, &documents_id, &source_id);

        ImGui::DockBuilderDockWindow("File", file_id);
        ImGui::DockBuilderDockWindow("Documents", documents_id);
        ImGui::DockBuilderDockWindow("Grammar Source", source_id);
        ImGui::DockBuilderDockWindow("Inspector", inspector_id);
        ImGui::DockBuilderDockWindow("Build Status", status_id);
        ImGui::DockBuilderFinish(dockspace_id);
    }

    ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);

    draw_save_as_dialog(state);
    draw_open_confirmation(state);
    ImGui::End();

    draw_file_toolbar(state);
    draw_documents_panel(state);
    draw_editor_panel(state);
    draw_output_panel(state);
    draw_status_bar(state);
}

} // namespace

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1440, 900, "ebnfc IDE");
    SetTargetFPS(60);
    rlImGuiSetup(true);

    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
    ImGui::GetStyle().WindowRounding = 5.0f;
    ImGui::GetStyle().FrameRounding = 4.0f;
    ImGui::GetStyle().WindowPadding = ImVec2(10.0f, 9.0f);
    ImGui::GetStyle().FramePadding = ImVec2(7.0f, 5.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_WindowBg] = ImVec4(0.075f, 0.087f, 0.11f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.105f, 0.13f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_Header] = ImVec4(0.16f, 0.31f, 0.34f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_Button] = ImVec4(0.16f, 0.30f, 0.33f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_ButtonHovered] = ImVec4(0.21f, 0.40f, 0.42f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.14f, 0.17f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_Tab] = ImVec4(0.12f, 0.17f, 0.20f, 1.0f);
    // ImGui::GetStyle().Colors[ImGuiCol_TabSelected] = ImVec4(0.17f, 0.31f, 0.33f, 1.0f);

    IdeState state;
    std::error_code error;
    // const fs::path initial_file = state.document_root / "ebnf_test.bnf";
    // if (fs::exists(initial_file, error) && !error)
    //     open_file(state, initial_file);

    while (!WindowShouldClose()) {

        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_O))
            state.request_path_focus = true;

        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_S)) {
            if (!state.current_file.empty())
                save_file(state, state.current_file);
            else
                state.show_save_as = true;
        }

        BeginDrawing();
        	ClearBackground(Color{19, 22, 28, 255});
        	rlImGuiBegin();
        		draw_workspace(state);
        	rlImGuiEnd();
        EndDrawing();
    }

    rlImGuiShutdown();
    CloseWindow();

    return 0;
}

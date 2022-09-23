#pragma once

#include <ros2/flow/imgui/MainWindow.h>

namespace ros2::flow::imgui {

class Scene {
public:

    typedef ros2::flow::gui::FlowContext GuiContext;

    static inline void draw_grid(MainWindow * mw, ImDrawList* draw_list) {
        ImU32 GRID_COLOR = IM_COL32(200, 200, 200, 40);
        float GRID_SZ = 64.0f;
        ImVec2 win_pos = ImGui::GetCursorScreenPos();
        ImVec2 canvas_sz = ImGui::GetWindowSize();
        for (float x = fmodf(mw->m_scrolling.x, GRID_SZ); x < canvas_sz.x; x += GRID_SZ)
            draw_list->AddLine(ImVec2(x, 0.0f) + win_pos, ImVec2(x, canvas_sz.y) + win_pos, GRID_COLOR);
        for (float y = fmodf(mw->m_scrolling.y, GRID_SZ); y < canvas_sz.y; y += GRID_SZ)
            draw_list->AddLine(ImVec2(0.0f, y) + win_pos, ImVec2(canvas_sz.x, y) + win_pos, GRID_COLOR);
    }

    static inline void draw_connections(MainWindow * mw, ImDrawList* draw_list) {
        draw_list->ChannelsSetCurrent(0); // Background
//        for (int link_idx = 0; link_idx < links.Size; link_idx++)
//        {
//            NodeLink* link = &links[link_idx];
//            Node* node_inp = &nodes[link->InputIdx];
//            Node* node_out = &nodes[link->OutputIdx];
//            ImVec2 p1 = offset + node_inp->GetOutputSlotPos(link->InputSlot);
//            ImVec2 p2 = offset + node_out->GetInputSlotPos(link->OutputSlot);
//            draw_list->AddBezierCurve(p1, p1 + ImVec2(+50, 0), p2 + ImVec2(-50, 0), p2, IM_COL32(200, 200, 100, 255), 3.0f);
//        }
    }

    static inline void draw_nodes(MainWindow * mw, ImDrawList* draw_list,ImGuiIO& io) {
        const ImVec2 offset = ImGui::GetCursorScreenPos() + mw->m_scrolling;


        // Display nodes
        for (auto it=mw->m_gui_context->getContext()->getObjects().cbegin();it!=mw->m_gui_context->getContext()->getObjects().cend();it++) {
            BaseObject * obj = (*it).get();

            long int nodeID = (long int) obj;
            ImGui::PushID(nodeID);

            Vector2 node_pos = mw->m_gui_context->getPos(obj);


            ImVec2 node_rect_min = offset + ImVec2(node_pos[0],node_pos[1]);

            // Display node contents first
            draw_list->ChannelsSetCurrent(1); // Foreground
            bool old_any_active = ImGui::IsAnyItemActive();
            ImGui::SetCursorScreenPos(node_rect_min + mw->m_NODE_WINDOW_PADDING);

//            float v;
            ImGui::BeginGroup(); // Lock horizontal position
            ImGui::Text("%s", obj->getClassName().c_str());
            ImGui::Text("%s", obj->getName().c_str());
//            ImGui::Separator();

//            auto windowWidth = ImGui::GetWindowSize().x;
//            auto textWidth   = ImGui::CalcTextSize("sldkfjs").x;
//            ImGui::SetCursorPosX((windowWidth - textWidth) * 0.5f);
//            ImGui::Text("sldkfjs");

//            ImGui::Text("sdfsdfsdfsdfsdfsd");

//            ImGui::Text("tata");

//            ImGui::SliderFloat("##value", &v, 0.0f, 1.0f, "Alpha %.2f");
//            ImGui::ColorEdit3("##color", &node->Color.x);
            ImGui::EndGroup();

            // Save the size of what we have emitted and whether any of the widgets are being used
            bool node_widgets_active = (!old_any_active && ImGui::IsAnyItemActive());
            ImVec2 newSize = ImGui::GetItemRectSize() + mw->m_NODE_WINDOW_PADDING + mw->m_NODE_WINDOW_PADDING;
            mw->m_gui_context->resize(obj,Vector2(newSize.x,newSize.y));
            Vector2 node_size = mw->m_gui_context->getSize(obj);

            ImVec2 node_rect_max = node_rect_min + ImVec2(node_size[0],node_size[1]);

            // Display node box
            draw_list->ChannelsSetCurrent(0); // Background
            ImGui::SetCursorScreenPos(node_rect_min);
            ImGui::InvisibleButton("node", ImVec2(node_size[0],node_size[1]));

            if (ImGui::IsItemHovered()) {
                mw->m_node_hovered_in_scene = nodeID;
                mw->m_open_context_menu |= ImGui::IsMouseClicked(1);
            }

            bool node_moving_active = ImGui::IsItemActive();

            if (node_widgets_active || node_moving_active)
                mw->m_node_selected = nodeID;

            if (node_moving_active && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
                Vector2 newPos = node_pos + Vector2(io.MouseDelta.x,io.MouseDelta.y);
                mw->m_gui_context->setPos(obj,newPos);
            }

            ImU32 node_bg_color = (mw->m_node_hovered_in_list == nodeID ||
                                   mw->m_node_hovered_in_scene == nodeID ||
                                   (mw->m_node_hovered_in_list == -1 && mw->m_node_selected == nodeID)) ? IM_COL32(75, 75, 75, 255) : IM_COL32(60, 60, 60, 255);

            draw_list->AddRectFilled(node_rect_min, node_rect_max, node_bg_color, 4.0f);
            draw_list->AddRect(node_rect_min, node_rect_max, IM_COL32(100, 100, 100, 255), 4.0f);

//            for (int slot_idx = 0; slot_idx < node->InputsCount; slot_idx++)
//                draw_list->AddCircleFilled(offset + node->GetInputSlotPos(slot_idx), mw->m_NODE_SLOT_RADIUS, IM_COL32(150, 150, 150, 150));

//            for (int slot_idx = 0; slot_idx < node->OutputsCount; slot_idx++)
//                draw_list->AddCircleFilled(offset + node->GetOutputSlotPos(slot_idx), mw->m_NODE_SLOT_RADIUS, IM_COL32(150, 150, 150, 150));

            ImGui::PopID();
        }
    }

    static inline void draw(MainWindow * mw,ImGuiIO& io) {
        ImGui::SameLine();
        ImGui::BeginGroup();



        // Create our child canvas
        ImGui::Text("Hold middle mouse button to scroll (%.2f,%.2f)", mw->m_scrolling.x, mw->m_scrolling.y);
        //    ImGui::SameLine(ImGui::GetWindowWidth() - 100);

        ImGui::Checkbox("Show grid", &mw->m_show_grid);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 1));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(60, 60, 70, 200));
        ImGui::BeginChild("scrolling_region", ImVec2(0, 0), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoMove);
        ImGui::PopStyleVar(); // WindowPadding
        ImGui::PushItemWidth(120.0f);

//        ImGuiStyle style;


        if (io.MouseClicked[0]) {
            ImGui::GetStyle().ScaleAllSizes(2.0);
//            ImGui::GetStyle().ScaleAllSizes(2.0);
        }

        if (io.MouseClicked[1]) {
            ImGui::GetStyle().ScaleAllSizes(0.5);
//            ImGui::GetStyle().ScaleAllSizes(0.5);
        }

        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        // Display grid000
        if (mw->m_show_grid)
            draw_grid(mw, draw_list);

        // Display links
        draw_list->ChannelsSplit(2);

            draw_connections(mw,draw_list);
            draw_nodes(mw,draw_list,io);

        draw_list->ChannelsMerge();

        // Scrolling
        if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0f))
            mw->m_scrolling = mw->m_scrolling + io.MouseDelta;

        ImGui::PopItemWidth();
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        ImGui::EndGroup();
    }

};

}

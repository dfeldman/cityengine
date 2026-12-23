// gallery_near.hpp — a landmark's builder has one mesh; what it may leave out from afar goes into LM_NEAR when the game gives it a place (landmarks_port.cpp), else into the one mesh
#pragma once
namespace geo {
struct MeshBuilder;
namespace walks { inline thread_local MeshBuilder* LM_NEAR = nullptr; }
}  // namespace geo

cmake_minimum_required(VERSION 3.10)
project(local)

find_package(OpenGL REQUIRED)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/src/utils/imgui)

add_subdirectory(external)

include_directories(
	external/glfw-3.1.2/include/
	external/glm-0.9.7.1/
	external/glad-opengl-3.3/include/
	external/tinygltf-2.9.3/
	external/
	src/utils/imgui/backends
	src/utils/imgui/
	src/utils/
	src/
)

add_executable(borealisCaelum
	src/main.cpp
	src/render/shader.cpp
	src/utils/utils.cpp
	src/utils/input.cpp
	${IMGUI_DIR}/imgui.cpp
	${IMGUI_DIR}/imgui_draw.cpp
	${IMGUI_DIR}/imgui_tables.cpp
	${IMGUI_DIR}/imgui_widgets.cpp
	${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
	${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_compile_options(borealisCaelum PRIVATE -O3)

target_link_libraries(borealisCaelum
	${OPENGL_LIBRARY}
	glfw
	glad
)

target_link_libraries(borealisCaelum
	${OPENGL_LIBRARY}
	glfw
	glad
)

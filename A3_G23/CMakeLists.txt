file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/mgl/*.cpp"
)

add_executable(A3_G23 ${SOURCES})

target_include_directories(A3_G23 PRIVATE 
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/mgl"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(A3_G23 PRIVATE 
    OpenGL::GL 
    glfw 
    GLEW::GLEW 
    glm::glm 
    assimp::assimp
)

file(GLOB SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.glsl")
foreach(SHADER ${SHADERS})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    file(CREATE_LINK "${SHADER}" "${CMAKE_CURRENT_BINARY_DIR}/${SHADER_NAME}" SYMBOLIC)
endforeach()

file(COPY ${SHADERS} DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")

# Recolhe todos os ficheiros fonte em src/ e mgl/
file(GLOB_RECURSE SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/mgl/*.cpp"
)

add_executable(A2_G23 ${SOURCES})

# Permite encontrar os headers tanto em A2_G23/ como em A2_G23/mgl/ e A2_G23/src/
target_include_directories(A2_G23 PRIVATE 
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/mgl"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(A2_G23 PRIVATE 
    OpenGL::GL 
    glfw 
    GLEW::GLEW 
    glm::glm 
    assimp::assimp
)

# Copia os ficheiros .glsl (shaders) para a pasta onde o executável é gerado
file(GLOB SHADERS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.glsl")
file(COPY ${SHADERS} DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")

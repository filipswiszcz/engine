#ifndef ARM_SHADER_H
#define ARM_SHADER_H

#include <fstream>
#include <string>

#ifdef __APPLE__
    #define GL_SILENCE_DEPRECATION
    #define GLFW_INCLUDE_GLCOREARB
    #include <GLFW/glfw3.h>
#else
    #include <GL/glew.h>
    #include <GLFW/glfw3.h>
#endif

#include "common.h"
#include "math.h" // temp

namespace renderer {

enum class shader_status : u8 {
    SUCCESS = 0,
    FILE_NOT_FOUND,
    COMPILATION_FAILED,
    LINK_FAILED,
    CREATION_FAILED,
    INVALID_PARAMETER
};

class shader {
public:
    shader() : program(0) {
        ids[0] = 0;
        ids[1] = 0;
    }
    shader_status initialize(std::string paths[2]); // dont use string you silly goose
    shader_status use(void);
    i32 get() const {return program;} // add asserts
    shader_status set(std::string name, f32 val);
    shader_status set(std::string name, f64 val);
    shader_status set(std::string name, i8 val);
    shader_status set(std::string name, i16 val);
    shader_status set(std::string name, i32 val);
    shader_status set(std::string name, i64 val);
    shader_status set(std::string name, u8 val);
    shader_status set(std::string name, u16 val);
    shader_status set(std::string name, u32 val);
    shader_status set(std::string name, u64 val);
    shader_status set(std::string name, v2 vec);
    shader_status set(std::string name, v3 vec);
    shader_status set(std::string name, v4 vec);
    // shader_status set(std::string name, m2 mat);
    // shader_status set(std::string name, m3 mat);
    shader_status set(std::string name, m4 mat);
private:
    i32 ids[2]; // [0] = vert, [1] = frag
    i32 program;
    std::string read(std::string &path);
    // shader_status read(std::string &path);
    shader_status compile(i32 &id, u32 type, const std::string &code); // i dont need args here probably
    shader_status link(void);
    // shader_status delete();
};

} // renderer

#endif // !ARM_SHADER_H
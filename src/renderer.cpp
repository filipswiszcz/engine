#include <vector>

#define CGLTF_IMPLEMENTATION
#include <cgltf/cgltf.h>

#include "renderer.h"

namespace renderer {

// public

renderer_status renderer::initialize(void * const memory_block, const size_t block_size) {
    if (this->allocator.initialize(memory_block, block_size) != core::allocator_status::SUCCESS) {
        return renderer_status::OUT_OF_MEMORY;
    }

    // camera
    glGenBuffers(1, &this->gpu.camera.ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, this->gpu.camera.ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(GPU_camera_data_t), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, this->gpu.camera.ubo);

    // grid
    glGenVertexArrays(1, &this->gpu.grid.vao);

    // mesh
    glGenBuffers(1, &this->gpu.mesh.ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, this->gpu.mesh.ubo);
    glBufferData(GL_UNIFORM_BUFFER, this->CHUNK_SIZE * sizeof(GPU_instance_data_t), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, this->gpu.mesh.ubo);

    // text..

    // line
    glGenVertexArrays(1, &this->gpu.line.vao);
    glGenBuffers(1, &this->gpu.line.vbo);
    glBindVertexArray(this->gpu.line.vao);
    glBindBuffer(GL_ARRAY_BUFFER, this->gpu.line.vbo);
    glBufferData(GL_ARRAY_BUFFER, this->MAX_LINES * sizeof(GPU_line_data_t), nullptr, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GPU_line_data_t), (void*) 0);
    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GPU_line_data_t), (void*) (sizeof(v3)));
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(GPU_line_data_t), (void*) (2 * sizeof(v3)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(GPU_line_data_t), (void*) ((2 * sizeof(v3)) + sizeof(v4)));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);

    // point
    glGenVertexArrays(1, &this->gpu.dot.vao);
    glGenBuffers(1, &this->gpu.dot.vbo);
    glBindVertexArray(this->gpu.dot.vao);
    glBindBuffer(GL_ARRAY_BUFFER, this->gpu.dot.vbo);
    glBufferData(GL_ARRAY_BUFFER, this->MAX_DOTS * sizeof(GPU_dot_data_t), nullptr, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GPU_dot_data_t), (void*) 0);
    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(GPU_dot_data_t), (void*) (sizeof(v3)));
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(GPU_dot_data_t), (void*) (sizeof(v3) + sizeof(v4)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);
}

void renderer::read_shaders(const char *path) { // temp solution
    // const std::filesystem::path directory{"res/shader"};
    // for (const std::filesystem::directory_entry &entry : std::filesystem::directory_iterator(directory)) {
    //     if (!entry.is_regular_file()) continue;
    //     std::cout << "file" << std::endl;
    // }

    std::string grid_paths[2] = {"res/shader/grid.vs", "res/shader/grid.fs"};
    std::string mesh_paths[2] = {"res/shader/mesh.vs", "res/shader/mesh.fs"};
    std::string line_paths[2] = {"res/shader/line.vs", "res/shader/line.fs"};
    std::string dot_paths[2] = {"res/shader/dot.vs", "res/shader/dot.fs"};

    this->shaders[DEBUG_RENDERER_GRID_SHADER_ID] = shader();
    this->shaders[DEBUG_RENDERER_GRID_SHADER_ID].initialize(grid_paths);

    this->shaders[DEBUG_RENDERER_MESH_SHADER_ID] = shader();
    this->shaders[DEBUG_RENDERER_MESH_SHADER_ID].initialize(mesh_paths);

    this->shaders[DEBUG_RENDERER_LINE_SHADER_ID] = shader();
    this->shaders[DEBUG_RENDERER_LINE_SHADER_ID].initialize(line_paths);

    this->shaders[DEBUG_RENDERER_DOT_SHADER_ID] = shader();
    this->shaders[DEBUG_RENDERER_DOT_SHADER_ID].initialize(dot_paths);

    glUniformBlockBinding(
        this->shaders[DEBUG_RENDERER_GRID_SHADER_ID].get(), 
        glGetUniformBlockIndex(this->shaders[DEBUG_RENDERER_GRID_SHADER_ID].get(), "u_Camera"), 1
    );

    glUniformBlockBinding(
        this->shaders[DEBUG_RENDERER_MESH_SHADER_ID].get(), 
        glGetUniformBlockIndex(this->shaders[DEBUG_RENDERER_MESH_SHADER_ID].get(), "u_Camera"), 1
    );

    glUniformBlockBinding(
        this->shaders[DEBUG_RENDERER_MESH_SHADER_ID].get(), 
        glGetUniformBlockIndex(this->shaders[DEBUG_RENDERER_MESH_SHADER_ID].get(), "u_Instances"), 0
    );

    glUniformBlockBinding(
        this->shaders[DEBUG_RENDERER_LINE_SHADER_ID].get(), 
        glGetUniformBlockIndex(this->shaders[DEBUG_RENDERER_LINE_SHADER_ID].get(), "u_Camera"), 1
    );

    glUniformBlockBinding(
        this->shaders[DEBUG_RENDERER_DOT_SHADER_ID].get(), 
        glGetUniformBlockIndex(this->shaders[DEBUG_RENDERER_DOT_SHADER_ID].get(), "u_Camera"), 1
    );
}

void renderer::read_textures(const char *path) {}

void renderer::read_meshes(const char *path) { // to complete destruction
    cgltf_options options = {};
    cgltf_data* data = nullptr;
    
    if (cgltf_parse_file(&options, path, &data) != cgltf_result_success) return;
    cgltf_load_buffers(&options, data, path);

    if (data->meshes_count == 0 || data->meshes[0].primitives_count == 0) {
        cgltf_free(data);
        return;
    }

    cgltf_primitive* prim = &data->meshes[0].primitives[0];
    cgltf_accessor* pos_acc = nullptr;
    for (cgltf_size i = 0; i < prim->attributes_count; ++i) {
        if (prim->attributes[i].type == cgltf_attribute_type_position) {
            pos_acc = prim->attributes[i].data;
            break;
        }
    }
    
    if (!pos_acc) {cgltf_free(data); return;}

    std::vector<v3> positions(pos_acc->count);
    cgltf_accessor_unpack_floats(pos_acc, (float*)positions.data(), pos_acc->count * 3);

    std::vector<u32> indices;
    if (prim->indices) {
        indices.resize(prim->indices->count);
        for (cgltf_size i = 0; i < prim->indices->count; ++i) {
            indices[i] = (u32)cgltf_accessor_read_index(prim->indices, i);
        }
    } else {
        indices.resize(pos_acc->count);
        for (u32 i = 0; i < pos_acc->count; ++i) indices[i] = i;
    }

    struct mesh mesh = {0};
    mesh.vert_counter = positions.size();
    mesh.ind_counter = indices.size();

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ibo);

    glBindVertexArray(mesh.vao);
    
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(v3), positions.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(u32), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(v3), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    this->meshes[2] = mesh; 

    cgltf_free(data);
}

void renderer::read_materials(const char *path) {}

void renderer::push_cmd(v4 color) {
    u64 key = 0;
    key |= ((u64) renderer_pass::DEPTH_PREPASS << 60);

    // renderer_command_t command = {
    //     .key = key,
    //     .type = renderer_command_type::GRID
    // };

    renderer_command_t command = {
        key,
        renderer_command_type::GRID
    };

    this->commands[this->cmd_counter++] = command;
}

void renderer::push_cmd(meID mesh, maID material, m4 transform, v4 tint) {
    if (this->cmd_counter >= MAX_INSTANCES) return;
    if (this->inst_counter >= MAX_INSTANCES) return;

    this->instances[this->inst_counter] = {transform, tint};

    u64 key = 0;
    key |= ((u64) renderer_pass::OPAQUE << 60);
    key |= ((u64) this->materials[material].shader << 44);
    key |= ((u64) material << 28);
    key |= ((u64) mesh << 12);

    renderer_command_t command = {
        key,
        renderer_command_type::MESH,
        mesh,
        material,
        this->inst_counter
    };

    this->commands[this->cmd_counter++] = command;
    this->inst_counter++;
}

void renderer::push_cmd(const char *text, v2 pos, f32 scale, v4 color) {}

void renderer::push_cmd(v3 start, v3 end, v4 color, f32 thickness) {

    this->lines[this->line_counter] = {start, end, color, thickness};

    u64 key = 0;
    key |= ((u64) renderer_pass::DEBUG << 60);

    // renderer_command_t command = {
    //     .key = key,
    //     .type = renderer_command_type::LINE,
    //     .index = this->line_counter
    // };

    // renderer_command_t command = {
    //     key,
    //     renderer_command_type::LINE,
    //     this->line_counter
    // };

    renderer_command_t command = {};
    command.key = key;
    command.type = renderer_command_type::LINE;
    command.instance = this->line_counter;

    this->commands[this->cmd_counter++] = command;
    this->line_counter++;
}

void renderer::push_cmd(v3 pos, v4 color, f32 thickness) {

    this->dots[this->dot_counter] = {pos, color, thickness};

    u64 key;
    key |= ((u64) renderer_pass::DEBUG << 60);

    renderer_command_t command = {};
    command.key = key;
    command.type = renderer_command_type::DOT;
    command.instance = this->dot_counter;

    this->commands[this->cmd_counter++] = command;
    this->dot_counter++;
}

// void renderer::draw(void) {
void renderer::draw(m4 view_proj, v3 cam_pos) {
    if (this->cmd_counter == 0) return;

    GPU_instance_data_t chunk[this->CHUNK_SIZE];
    u32 chunks = 0, chunkstances = 0;

    // GPU_camera_data_t camera = {.view_proj = view_proj, .pos = cam_pos, .padd = 0.0f};
    GPU_camera_data_t camera = {view_proj, cam_pos, 0.0f};
    glBindBuffer(GL_UNIFORM_BUFFER, this->gpu.camera.ubo);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(GPU_camera_data_t), &camera);

    std::sort(this->commands, this->commands + this->cmd_counter, 
        [](const renderer_command_t &a, const renderer_command_t &b) {
            return a.key < b.key;
    });

    shID shader = 0xFFFF;
    maID material = 0xFFFF;

    for (u32 i = 0; i < this->cmd_counter; i++) {
        renderer_command_t *command = &this->commands[i];
        switch (command->type) {
            case renderer_command_type::GRID: {
                this->shaders[DEBUG_RENDERER_GRID_SHADER_ID].use();

                glBindVertexArray(this->gpu.grid.vao);

                glDepthMask(GL_FALSE); // temp?
                glDrawArrays(GL_TRIANGLES, 0, 6);
                glDepthMask(GL_TRUE);

                // std::cout << "GRID" << std::endl;

                shader = 0xFFFF;
                break;
            }
            case renderer_command_type::MESH: {
                if (chunkstances >= this->CHUNK_SIZE) {
                    glBindBuffer(GL_UNIFORM_BUFFER, this->gpu.mesh.ubo);
                    glBufferSubData(GL_UNIFORM_BUFFER, 0, chunkstances * sizeof(GPU_instance_data_t), chunk);
                    chunkstances = 0;
                    chunks++;
                }

                chunk[chunkstances] = this->instances[command->instance];

                glBindBuffer(GL_UNIFORM_BUFFER, this->gpu.mesh.ubo);
                glBufferSubData(GL_UNIFORM_BUFFER, chunkstances * sizeof(GPU_instance_data_t), sizeof(GPU_instance_data_t), &chunk[chunkstances]);

                if (this->materials[command->material].shader != shader) {
                    shader = this->materials[command->material].shader;
                    this->shaders[shader].use();
                }

                this->shaders[shader].set("u_Index", chunkstances);

                glBindVertexArray(this->meshes[command->mesh].vao);
                glDrawElements(GL_TRIANGLES, this->meshes[command->mesh].ind_counter, GL_UNSIGNED_INT, 0);

                // std::cout << "MESH" << std::endl;

                chunkstances++;
                break;
            }
            case renderer_command_type::LINE: {
                if ((this->cmd_counter - 1) == i || this->commands[i + 1].type != renderer_command_type::LINE) {
                    this->shaders[DEBUG_RENDERER_LINE_SHADER_ID].use();

                    glBindVertexArray(this->gpu.line.vao);
                    glBindBuffer(GL_ARRAY_BUFFER, this->gpu.line.vbo);
                    glBufferSubData(GL_ARRAY_BUFFER, 0, this->line_counter * sizeof(GPU_line_data_t), this->lines);

                    glLineWidth(this->lines[command->instance].thickness); // does it even work somewhere?

                    glDisable(GL_DEPTH_TEST); // temp?
                    glDepthMask(GL_FALSE);
                    glDrawArraysInstanced(GL_LINES, 0, 2, this->line_counter);
                    glEnable(GL_DEPTH_TEST);
                    glDepthMask(GL_TRUE);

                    // std::cout << "LINE" << std::endl;

                    glLineWidth(1.0f);
                    shader = 0xFFFF;
                    break;
                }
                break;
            }
            case renderer_command_type::DOT: {
                if ((this->cmd_counter - 1) == i || this->commands[i + 1].type != renderer_command_type::DOT) {
                    this->shaders[DEBUG_RENDERER_DOT_SHADER_ID].use();

                    glBindVertexArray(this->gpu.dot.vao);
                    glBindBuffer(GL_ARRAY_BUFFER, this->gpu.dot.vbo);
                    glBufferSubData(GL_ARRAY_BUFFER, 0, this->dot_counter * sizeof(GPU_dot_data_t), this->dots);

                    glDrawArraysInstanced(GL_POINTS, 0, 1, this->dot_counter);

                    // std::cout << "DOT" << std::endl;

                    glPointSize(1.0f);
                    shader = 0xFFFF;
                    break;
                }
                break;
            }
        }
    }

    this->cmd_counter = 0;
    this->inst_counter = 0;
    this->line_counter = 0;
    this->dot_counter = 0;
}

void renderer::terminate(void) {}

// protected

void renderer::init_preview_cube(void) {
    struct mesh mesh = {0};
    mesh.vert_counter = 8;
    mesh.ind_counter = 36;

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ibo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, 8 * sizeof(v3), PREVIEW_CUBE_VERTICES, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 36 * sizeof(u32), PREVIEW_CUBE_INDICES, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(v3), (void*) 0);
    glEnableVertexAttribArray(0);

    this->meshes[0] = mesh;

    // std::unordered_map<v3, > map;
    // for (u32 i = 0; i < 33; i += 3) {
    //     i32 face[3] = {
    //         PREVIEW_CUBE_INDICES[i], 
    //         PREVIEW_CUBE_INDICES[i + 1], 
    //         PREVIEW_CUBE_INDICES[i + 2]
    //     };

    //     std::cout << face[0] << face[1] << face[2] << std::endl;

    //     i32 next_face[3] = {
    //         PREVIEW_CUBE_INDICES[i + 3], 
    //         PREVIEW_CUBE_INDICES[i + 4], 
    //         PREVIEW_CUBE_INDICES[i + 5]
    //     };

    //     std::cout << "> " << next_face[0] << next_face[1] << next_face[2] << std::endl;
    // }
}

void renderer::init_preview_cone(void) {
    struct mesh mesh = {0};
    mesh.vert_counter = 10;
    mesh.ind_counter = 48;

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);
    glGenBuffers(1, &mesh.ibo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, 10 * sizeof(v3), PREVIEW_CONE_VERTICES, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 48 * sizeof(u32), PREVIEW_CONE_INDICES, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(v3), (void*) 0);
    glEnableVertexAttribArray(0);

    this->meshes[1] = mesh;
}

// private

texture_status texture::initialize(std::string path) {
    return texture_status::SUCCESS;
}

texture_status texture::bind(void) {
    return texture_status::SUCCESS;
}

texture_status texture::destroy(void) {
    return texture_status::SUCCESS;
}

}
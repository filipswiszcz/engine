#include "engine.h"

namespace core {

// public

engine_status engine::initialize(void) {

    // glfw
    if (!ENGINE_ASSERT(glfwInit())) {
        return engine_status::GLFW_FAILED; // yeah, i did broo
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GL_FALSE);
#endif
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);

    this->platform.width = ENGINE_WINDOW_WIDTH;
    this->platform.height = ENGINE_WINDOW_HEIGHT;
    this->platform.name = ENGINE_WINDOW_NAME;
    this->platform.window = glfwCreateWindow(this->platform.width, this->platform.height, this->platform.name.c_str(), NULL, NULL);
    if (!ENGINE_ASSERT(this->platform.window)) {
        return engine_status::GLFW_FAILED;
    }

    glfwMakeContextCurrent(this->platform.window);
    glfwSetWindowUserPointer(this->platform.window, this);
    glfwSetFramebufferSizeCallback(this->platform.window, framebuffer_size_callback);
    glfwSetKeyCallback(this->platform.window, key_callback);
    // glfwSetInputMode(this->platform.window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSwapInterval(1);

    for (u32 i = 0; i < 512; i++) {
        this->platform.kstates[i] = GLFW_RELEASE;
    }

    // glew
#ifndef __APPLE__
    glewExperimental = 1;
    if (!ENGINE_ASSERT(!glewInit())) {
        return engine_status::GLEW_FAILED;
    }
#endif

    glViewport(0, 0, this->platform.width, this->platform.height);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f); // do i need it here?

    // memory
    sys_allocator allocator;
    allocation_result mem_sys_alloc_result = allocator.allocate(SYS_MEMORY_CAPACITY);
    if (mem_sys_alloc_result.status != allocator_status::SUCCESS) {
        return engine_status::OUT_OF_MEMORY;
    }

    allocator_status mem_sys_alloc_status = this->allocator.initialize(mem_sys_alloc_result.block, SYS_MEMORY_CAPACITY);
    if (mem_sys_alloc_status != allocator_status::SUCCESS) {
        return engine_status::OUT_OF_MEMORY;
    }

    // assets
    allocation_result mem_asset_alloc_result = this->allocator.allocate(ASSET_REGISTRY_MEMORY_CAPACITY);
    if (mem_asset_alloc_result.status != allocator_status::SUCCESS) {
        return engine_status::OUT_OF_MEMORY;
    }
    
    asset_registry_status asset_reg_init_status = this->asset_registry.initialize(mem_asset_alloc_result.block, ASSET_REGISTRY_MEMORY_CAPACITY);
    if (asset_reg_init_status != asset_registry_status::SUCCESS) {
        return engine_status::ASSET_REGISTRY_ERROR;
    }

    this->asset_registry.index_assets("res");

    // renderer
    allocation_result mem_render_alloc_result = this->allocator.allocate(RENDERER_MEMORY_CAPACITY);
    if (mem_render_alloc_result.status != allocator_status::SUCCESS) {
        return engine_status::OUT_OF_MEMORY;
    }

    (void) this->renderer.initialize(mem_render_alloc_result.block, RENDERER_MEMORY_CAPACITY);
    this->renderer.read_shaders("res");
    this->renderer.read_meshes("res/model/johnny.glb");

    this->renderer.init_preview_cube(); // preview
    this->renderer.init_preview_cone(); // preview
    // this->collider.pos = {0.0f, 2.0f, 0.0f}; // preview
    // this->collider.radius = 1.0f; // preview

    // camera
    this->camera.pos = {0.0f, 4.0f, 4.0f};
    this->camera.tpos = normalize(v3{0.0f, -0.5f, -1.0f});
    this->camera.hpos = {0.0f, 1.0f, 0.0f};
    this->camera.yaw = degrees(atan2(this->camera.tpos.z, this->camera.tpos.x));
    this->camera.pitch = degrees(asin(this->camera.tpos.y));
    this->camera.mx = 0.0;
    this->camera.my = 0.0;
    this->camera.speed = 4.0f;
    this->camera.sens = 0.1f;
    this->camera.lock = 0;

    // gizmo
    this->gizmo.type = gizmo_type::TRANSLATE;
    this->gizmo.pos = {0.0f, 2.0f, 0.0f};
    this->gizmo.mx = 0.0;
    this->gizmo.my = 0.0;
    this->gizmo.colliders[0] = {{0.1f, 1.98f, -0.02f}, {1.0f, 2.02f, 0.02f}, 0};
    this->gizmo.colliders[1] = {{-0.02f, 2.1f, -0.02f}, {0.02f, 3.0f, 0.02f}, 0};
    this->gizmo.colliders[2] = {{-0.02f, 1.98f, 0.1f}, {0.02f, 2.02f, 1.0f}, 0};
    this->gizmo.colors[0] = {1.0f, 0.0f, 0.0f, 1.0f};
    this->gizmo.colors[1] = {0.0f, 1.0f, 0.0f, 1.0f};
    this->gizmo.colors[2] = {0.0f, 0.0f, 1.0f, 1.0f};
    this->gizmo.step = 0.1f;
    this->gizmo.visible = 0;
    this->gizmo.lock = 0;

    // objects ultra temp
    this->objects[0].id = 0;
    this->objects[0].pos = v3{0.0f, 0.0f, 0.0f};
    this->objects[0].origin = v3{0.0f, 0.0f, 0.0f};
    this->objects[0].collider.min = {-0.5f, -0.5f, 0.5f};
    this->objects[0].collider.max = {0.5f, 0.5f, -0.5f};
    this->objects[0].color = {0.0f, 0.0f, 0.0f, 1.0f};

    this->objects[1].id = 0;
    this->objects[1].pos = v3{2.0f, 4.0f, 6.0f};
    this->objects[1].origin = v3{0.0f, 0.0f, 0.0f};
    this->objects[1].collider.min = {1.5f, 3.5f, 5.5f};
    this->objects[1].collider.max = {2.5f, 4.5f, 6.5f};
    this->objects[1].color = {0.0f, 0.0f, 0.0f, 1.0f};

    this->objects[2].id = 0;
    this->objects[2].pos = v3{-2.0f, 1.0f, 8.0f};
    this->objects[2].origin = v3{0.0f, 0.0f, 0.0f};
    this->objects[2].collider.min = {-2.5f, 0.5f, 7.5f};
    this->objects[2].collider.max = {-1.5f, 1.5f, 8.5f};
    this->objects[2].color = {0.0f, 0.0f, 0.0f, 1.0f};

    this->objects[3].id = 0;
    this->objects[3].pos = v3{-5.0f, 0.0f, 0.0f};
    this->objects[3].origin = v3{0.0f, 0.0f, 0.0f};
    this->objects[3].collider.min = {-5.5f, -0.5f, 0.5f};
    this->objects[3].collider.max = {-4.5f, 0.5f, -0.5f};
    this->objects[3].color = {0.0f, 0.0f, 0.0f, 1.0f};

    // engine
    this->mode = viewport_mode::SELECTION;

    // clock
    this->clock.lft = glfwGetTime();

    return engine_status::SUCCESS;
}

void engine::tick(void) {
    while (!glfwWindowShouldClose(this->platform.window)) {

        // clock
        const double time = glfwGetTime();
        this->clock.dt = time - this->clock.lft;
        this->clock.lft = time;
        
        this->clock.framerate.timer += this->clock.dt;
        this->clock.framerate.counter++;
        if (this->clock.framerate.timer >= 1.0) {
            this->clock.framerate.timer -= 1.0;
            this->clock.framerate.counter = 0;
        }

        if (this->clock.dt > 0.25) {
            this->clock.dt = 0.25;
        }

        this->clock.phys.accum += this->clock.dt;
        
        while (this->clock.phys.accum >= ENGINE_CLOCK_SIMULATION_FIXED_TIMESTEP) {

            this->handle_keyboard();
            this->handle_mouse();

            //..

            this->clock.phys.accum -= ENGINE_CLOCK_SIMULATION_FIXED_TIMESTEP; 
        }

        this->clock.anim.accum += this->clock.dt;

        while (this->clock.anim.accum >= ENGINE_CLOCK_ANIMATION_FIXED_TIMESTEP) {

            //..

            this->clock.anim.accum -= ENGINE_CLOCK_ANIMATION_FIXED_TIMESTEP;
        }

        // renderer
        this->projection = perspective(radians(90.0f), ((float) this->platform.width / (float) this->platform.height), 0.01f, 100.0f);
        this->view = look_at(this->camera.pos, (this->camera.pos + this->camera.tpos), this->camera.hpos);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        this->renderer.push_cmd({1.0f, 1.0f, 1.0f, 1.0f}); // grid

        if (this->gizmo.visible) { // gizmo
            this->renderer.push_cmd(this->gizmo.pos + v3{0.1f, 0.0f, 0.0f}, this->gizmo.pos + v3{1.0f, 0.0f, 0.0f}, this->gizmo.colors[0], 2.0f);
            this->renderer.push_cmd(this->gizmo.pos + v3{0.0f, 0.1f, 0.0f}, this->gizmo.pos + v3{0.0f, 1.0f, 0.0f}, this->gizmo.colors[1], 2.0f);
            this->renderer.push_cmd(this->gizmo.pos + v3{0.0f, 0.0f, 0.1f}, this->gizmo.pos + v3{0.0f, 0.0f, 1.0f}, this->gizmo.colors[2], 2.0f);

            m4 models[3] = {m4{1.0f}, m4{1.0f}, m4{1.0f}};
            models[0] = scale(models[0], v3{0.04f, 0.1f, 0.04f});
            models[0] = rotate(models[0], 90.0f, v3{0.0f, 0.0f, 1.0f});
            models[0] = translate(models[0], this->gizmo.pos + v3{1.05f, 0.0f, 0.0f});
            this->renderer.push_cmd(1, 0, models[0], this->gizmo.colors[0]);
            models[1] = scale(models[1], v3{0.04f, 0.1f, 0.04f});
            models[1] = translate(models[1], (this->gizmo.pos + v3{0.0f, 1.05f, 0.0f}));
            this->renderer.push_cmd(1, 0, models[1], this->gizmo.colors[1]);
            models[2] = scale(models[2], v3{0.04f, 0.1f, 0.04f});
            models[2] = rotate(models[2], -90.0f, v3{1.0f, 0.0f, 0.0f});
            models[2] = translate(models[2], this->gizmo.pos + v3{0.0f, 0.0f, 1.05f});
            this->renderer.push_cmd(1, 0, models[2], this->gizmo.colors[2]);
        }

        for (u32 i = 0; i < 4; i++) {
            m4 model(1.0f);
            model = translate(model, this->objects[i].pos);
            this->renderer.push_cmd(this->objects[i].id, 0, model, this->objects[i].color); // cube
        }

        m4 mmodel(1.0f);
        mmodel = translate(mmodel, v3{0.0f, 0.0f, 0.0f});
        this->renderer.push_cmd(2, 0, mmodel, v4{0.8f, 0.8f, 0.8f, 1.0f});

        this->renderer.draw((this->projection * this->view), this->camera.pos);

        glfwSwapBuffers(this->platform.window);
        glfwPollEvents();
    }
}

void engine::terminate(void) {
    glfwTerminate();
    sys_allocator allocator;
    (void) allocator.free(this->allocator.get_head(), SYS_MEMORY_CAPACITY);
}

// private

void engine::framebuffer_size_callback(GLFWwindow *window, i32 width, i32 height) {
    glViewport(0, 0, width, height);
}

void engine::key_callback(GLFWwindow *window, i32 key, i32 scancode, i32 action, i32 mods) {
    engine *engine = static_cast<class engine*>(glfwGetWindowUserPointer(window));
    if (engine != nullptr) engine->register_key(key, action);
}

void engine::register_key(i32 key, i32 action) {
    if (key < 0 && key > 511) return;
    if (action == GLFW_PRESS) this->platform.keys[key] = 1;
    else if (action == GLFW_RELEASE) this->platform.keys[key] = 0;
}

void engine::handle_keyboard(void) {
    if (this->mode == viewport_mode::ROAM) {
        if (this->platform.keys[GLFW_KEY_W] == GLFW_PRESS) {
            this->camera.pos = (this->camera.pos + (this->camera.tpos * this->camera.speed * this->clock.dt));
        }
        if (this->platform.keys[GLFW_KEY_S] == GLFW_PRESS) {
            this->camera.pos = (this->camera.pos - (this->camera.tpos * this->camera.speed * this->clock.dt));
        }
        if (this->platform.keys[GLFW_KEY_A] == GLFW_PRESS) {
            this->camera.pos = (this->camera.pos - (normalize(cross(this->camera.tpos, this->camera.hpos)) * (this->camera.speed * this->clock.dt)));
        }
        if (this->platform.keys[GLFW_KEY_D] == GLFW_PRESS) {
            this->camera.pos = (this->camera.pos + (normalize(cross(this->camera.tpos, this->camera.hpos)) * (this->camera.speed * this->clock.dt)));
        }
    }
    if (this->platform.keys[GLFW_KEY_ESCAPE] == GLFW_PRESS) {
        glfwSetWindowShouldClose(this->platform.window, 1);
    }

    const i32 key_f11 = glfwGetKey(this->platform.window, GLFW_KEY_F11);
    if (key_f11 == GLFW_PRESS && this->platform.kstates[GLFW_KEY_F11] == GLFW_RELEASE) {
        if (this->is_fullscreen) {
            glfwSetWindowMonitor(this->platform.window, nullptr, 100, 100, this->platform.width, this->platform.height, GLFW_DONT_CARE);
            this->is_fullscreen = 0;
        } else {
            GLFWmonitor *monitor = glfwGetPrimaryMonitor();
            const GLFWvidmode *mode = glfwGetVideoMode(monitor);
            glfwSetWindowMonitor(this->platform.window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
            this->is_fullscreen = 1;
        }
    }

    this->platform.kstates[GLFW_KEY_F11] = key_f11;
}

void engine::handle_mouse(void) { // handle more things than only camera hrere lol
    if (glfwGetMouseButton(this->platform.window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS) {
        if (this->mode != viewport_mode::ROAM) { // do it with events or smth (works for now)
            this->mode = viewport_mode::ROAM;
            glfwSetInputMode(this->platform.window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            glfwSetCursorPos(this->platform.window, this->camera.mx, this->camera.my);
        }
    } else if (glfwGetMouseButton(this->platform.window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_RELEASE) {
        if (this->mode != viewport_mode::SELECTION) {
            this->mode = viewport_mode::SELECTION;
            glfwSetInputMode(this->platform.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
    }

    f64 mx, my;
    glfwGetCursorPos(this->platform.window, &mx, &my);
    
    if (this->mode == viewport_mode::SELECTION) {
        f32 x = (2.0f * mx) / this->platform.width - 1.0f;
        f32 y = 1.0f - (2.0f * my) / this->platform.height;

        v4 clip_pos = {x, y, -1.0f, 1.0f};
        v4 ray_view = inverse(this->projection) * clip_pos;
        ray_view.z = -1.0f;
        ray_view.w = 0.0f;

        v4 ray = (inverse(this->view) * ray_view);
        v3 direction = normalize({ray.x, ray.y, ray.z});

        // if (check_sphere_intersection(this->camera.pos, direction, this->collider.pos, this->collider.radius)) {
        //     // std::cout << "hit" << std::endl;
        // } else {}

        // if (glfwGetMouseButton(this->platform.window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        //     u8 collided = 0;
        //     for (u32 i = 0; i < 4; i++) {
        //         if (check_aabb_collision(this->camera.pos, direction, this->objects[i].collider)) {
        //             if (this->selected_obj != i) {
        //                 this->objects[i].color.w = 0.8f;
        //                 this->selected_obj = i;
        //             }

        //             this->gizmo.pos = this->objects[i].pos;
        //             this->gizmo.colliders[0] = {
        //                 {this->gizmo.pos.x + 0.1f, this->gizmo.pos.y - 0.02f, this->gizmo.pos.z - 0.02f}, 
        //                 {this->gizmo.pos.x + 1.0f, this->gizmo.pos.y + 0.02f, this->gizmo.pos.z + 0.02f}, 
        //                 0
        //             };
        //             this->gizmo.colliders[1] = {
        //                 {this->gizmo.pos.x - 0.02f, this->gizmo.pos.y + 0.1f, this->gizmo.pos.z - 0.02f}, 
        //                 {this->gizmo.pos.x + 0.02f, this->gizmo.pos.y + 1.0f, this->gizmo.pos.z + 0.02f}, 
        //                 0
        //             };
        //             this->gizmo.colliders[2] = {
        //                 {this->gizmo.pos.x - 0.02f, this->gizmo.pos.y - 0.02f, this->gizmo.pos.z + 0.1f}, 
        //                 {this->gizmo.pos.x + 0.02f, this->gizmo.pos.y + 0.02f, this->gizmo.pos.z + 1.0f}, 
        //                 0
        //             };
        //             this->gizmo.visible = 1;

        //             collided = 1;
        //         }
        //     }

        //     if (!collided) {
        //         this->gizmo.visible = 0;
        //         this->objects[selected_obj].color.w = 1.0f;
        //         this->selected_obj = -1;
        //     }
        // }

        if (glfwGetMouseButton(this->platform.window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_RELEASE) {
            this->gizmo.lock = 0;
            glfwSetInputMode(this->platform.window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }

        if (!this->gizmo.lock) {
            for (u32 i = 0; i < 3; i++) {
                if (check_aabb_collision(this->camera.pos, direction, this->gizmo.colliders[i])) {
                    if ((glfwGetMouseButton(this->platform.window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)) {
                        this->gizmo.axis = i;
                        this->gizmo.lock = 1;
                        glfwSetInputMode(this->platform.window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
                        break;
                    }
                    this->gizmo.colors[i].w = 0.8f;
                } else {
                    this->gizmo.colors[i].w = 1.0f;
                }
            }
        }

        if (this->gizmo.lock) {
            f32 xdelta = ((mx - this->gizmo.mx) * 0.01f);
            f32 ydelta = ((this->gizmo.my - my) * 0.01f);

            v3 right = normalize(cross(this->camera.tpos, this->camera.hpos));
            v3 up = normalize(cross(right, this->camera.tpos));

            v3 axis = {0.0f, 0.0f, 0.0f};
            if (this->gizmo.axis == 0) axis.x = 1.0f;
            else if (this->gizmo.axis == 1) axis.y = 1.0f;
            else if (this->gizmo.axis == 2) axis.z = 1.0f;

            f32 xdir = dot(right, axis);
            f32 ydir = dot(up, axis);

            f32 adelta = (xdelta * xdir) + (ydelta * ydir);

            if (std::abs(adelta) >= this->gizmo.step) {
                f32 step = std::trunc(adelta / this->gizmo.step) * this->gizmo.step;
                
                this->gizmo.mx += ((step * xdir) / 0.01f);
                this->gizmo.my -= ((step * ydir) / 0.01f);
            
                if (this->gizmo.axis == 0) {
                    this->gizmo.pos.x += step;
                    for (u32 i = 0; i < 3; i++) {
                        this->gizmo.colliders[i].min.x += step;
                        this->gizmo.colliders[i].max.x += step;
                    }
                } else if (this->gizmo.axis == 1) {
                    this->gizmo.pos.y += step;
                    for (u32 i = 0; i < 3; i++) {
                        this->gizmo.colliders[i].min.y += step;
                        this->gizmo.colliders[i].max.y += step;
                    }
                } else if (this->gizmo.axis == 2) {
                    this->gizmo.pos.z += step;
                    for (u32 i = 0; i < 3; i++) {
                        this->gizmo.colliders[i].min.z += step;
                        this->gizmo.colliders[i].max.z += step;
                    }
                }
            }
        }

        if (!this->gizmo.lock) {
            this->gizmo.mx = mx;
            this->gizmo.my = my;
        }
    }

    if (this->mode == viewport_mode::ROAM) {
        f32 offset_x = ((mx - this->camera.mx) * this->camera.sens);
        f32 offset_y = ((this->camera.my - my) * this->camera.sens);

        this->camera.mx = mx;
        this->camera.my = my;

        this->camera.yaw = (this->camera.yaw + offset_x);
        this->camera.pitch = (this->camera.pitch + offset_y);

        if (this->camera.pitch > 89.0f) this->camera.pitch = 89.0f;
        if (this->camera.pitch < -89.0f) this->camera.pitch = -89.0f;

        v3 direction = {
            (cos(radians(this->camera.yaw)) * cos(radians(this->camera.pitch))),
            sin(radians(this->camera.pitch)),
            (sin(radians(this->camera.yaw)) * cos(radians(this->camera.pitch)))
        };

        this->camera.tpos = normalize(direction);
    }
}

void engine::update_gizmo(void) {}

} // namespace core
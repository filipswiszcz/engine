#include "device.h"

i32 main(void) {
    core::engine engine;
    core::engine_status engine_init_status = engine.initialize();
    if (engine_init_status != core::engine_status::SUCCESS) {
        return 1;
    }
    engine.tick();
    engine.terminate();
    return 0;
}
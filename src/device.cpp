#include "device.h"

i32 main(void) {
    core::engine engine;
    engine.initialize();
    engine.tick();
    engine.terminate();
    return 0;
}
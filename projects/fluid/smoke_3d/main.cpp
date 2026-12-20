#include "smoke_3d.h"

int main(int argc, char** argv) {
    namespace gas = cubey::projects::fluid::gas;
    return gas::run(argc, argv, gas::make_smoke_3d(CUBEY_GAS_SHADER_DIR));
}

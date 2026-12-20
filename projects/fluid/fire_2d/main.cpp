#include "gas_2d.h"

int main(int argc, char** argv) {
    namespace gas = cubey::projects::fluid::gas;
    return gas::run(argc, argv, gas::make_gas_2d(gas::Burner::Flame, CUBEY_GAS_SHADER_DIR));
}

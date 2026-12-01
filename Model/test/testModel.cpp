#include "Model/Model.h"
#include <iostream>

int main() {
    std::vector<Model> models;

    models.emplace_back(100.0, 10000, 0.5); // (L, N, T)
    models.emplace_back(10000, 0.01, 0.5); // (N, rho, T)
    models.emplace_back(10.5, 10000, 0.85); // (L, N, T)

    std::cout << 2.0/3.0*models[0].kineticEnergy()/models[0].getN() << std::endl;
    std::cout << 2.0/3.0*models[1].kineticEnergy()/models[1].getN() << std::endl;
    std::cout << 2.0/3.0*models[2].kineticEnergy()/models[2].getN() << std::endl;

    return 0;
}
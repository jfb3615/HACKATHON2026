#include "Model/Model.h"
#include <iostream>

int main() {
    std::vector<Model> models;

    models.emplace_back(100.0, 1000, 0.5); // (L, N, T)

    
    std::cout << "Temp: " << 2.0/3.0*models[0].kineticEnergy()/models[0].getN() << std::endl;
    std::cout << "T:    " << models[0].kineticEnergy() << std::endl;
    std::cout << "U:    " << models[0].potentialEnergy() << std::endl;
    std::cout << "E:    " << models[0].totalEnergy() << std::endl;
    std::cout << "V:    " << models[0].virial() << std::endl;

    return 0;
}
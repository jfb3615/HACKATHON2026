#include "Model/Model.h"
#include <deque>

int main() {
    std::deque<Model> models;

    models.emplace_back(100.0, 10000, 0.5); // (L, N, T)
    
    std::cout << "U: " << models[0].potentialEnergy() << std::endl;
    std::cout << "K: " << models[0].kineticEnergy() << std::endl;
    std::cout << "E: " << models[0].totalEnergy() << std::endl;
    std::cout << "V: " << models[0].virial() << std::endl;
    std::cout << "T: " << models[0].temperature() << std::endl;
    std::cout << "P: " << models[0].pressure() << std::endl << std::endl;

    models[0].move(10, models[0].getX(11)-models[0].getX(10));

    std::cout << "U: " << models[0].potentialEnergy() << std::endl;
    std::cout << "K: " << models[0].kineticEnergy() << std::endl;
    std::cout << "E: " << models[0].totalEnergy() << std::endl;
    std::cout << "V: " << models[0].virial() << std::endl;
    std::cout << "T: " << models[0].temperature() << std::endl;
    std::cout << "P: " << models[0].pressure() << std::endl << std::endl;

    models[0].move(10, Eigen::Vector3d({0.5, 0.5, 0.5}));
    models[0].update();
    models[0].kick(10, {100.0,100.0,100.0});

    std::cout << "U: " << models[0].potentialEnergy() << std::endl;
    std::cout << "K: " << models[0].kineticEnergy() << std::endl;
    std::cout << "E: " << models[0].totalEnergy() << std::endl;
    std::cout << "V: " << models[0].virial() << std::endl;
    std::cout << "T: " << models[0].temperature() << std::endl;
    std::cout << "P: " << models[0].pressure() << std::endl << std::endl;


    return 0;
}
#ifndef Model_h
#define Model_h 1

#include <cmath>
#include <random>
#include <vector>
#include <numbers>
#include <iostream>
#include <algorithm>
#include <Eigen/Dense>

class Model {
    public:
        Model(double length, size_t N, double initial_temp, int seed=234); // Uniform random positions with velocities from Boltzmann distrubution with temperature T
        
        double kineticEnergy() const; // Calculates and returns total kinetic energy of the system
        double potentialEnergy() const; // Calculates and returns total potential energy of the system
        double totalEnergy() const; // Calculates and returns total energy of the system
        double virial() const; // Calculates and returns the virial of the system
        
        std::pair<double, Eigen::Vector3d> move(size_t i, const Eigen::Vector3d &dx);
        std::pair<double, Eigen::Vector3d> kick(size_t i, const Eigen::Vector3d &dv);
        std::tuple<double, Eigen::Vector3d, Eigen::Vector3d> move_and_kick(size_t i, const Eigen::Vector3d &dx, const Eigen::Vector3d &dv);
        
        double updateAcceleration();

        size_t getN() const;
        Eigen::Vector3d getX(size_t i) const;
        Eigen::Vector3d getV(size_t i) const;
        
    private:
        double L;
        double rcSquared{2.5};
        
        std::vector<Eigen::Vector3d> x;
        std::vector<Eigen::Vector3d> v;
        std::vector<Eigen::Vector3d> a;

        std::mt19937 engine;
};
#include "Model.icc"
#endif
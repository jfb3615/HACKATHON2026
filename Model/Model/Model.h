#ifndef Model_h
#define Model_h 1

#include <cmath>
#include <random>
#include <vector>
#include <numbers>
#include <iostream>
#include <Eigen/Dense>

class Model {
    public:
        // Uniform random positions with velocities from Boltzmann distrubution with temperature T
        Model(double length, size_t N, double initial_temp, int seed=234);
        Model(size_t N, double rho, double initial_temp, int seed=234);
        
        double kineticEnergy() const; // Calculates and returns total kinetic energy of the system
        double potentialEnergy() const; // Calculates and returns total potential energy of the system
        double totalEnergy() const; // Calculates and returns total energy of the system
        double virial() const; // Calculates and returns the virial of the system
        
        // All return change in total energy of the system and then the updated position/velocity vectors of the ith particle
        std::pair<double, Eigen::Vector3d> move(size_t i, const Eigen::Vector3d &dx);
        std::pair<double, Eigen::Vector3d> kick(size_t i, const Eigen::Vector3d &dv);
        std::tuple<double, Eigen::Vector3d, Eigen::Vector3d> move_and_kick(size_t i, const Eigen::Vector3d &dx, const Eigen::Vector3d &dv);
        
        // Evaluates potentials and updates the current accleration vectors on all particles
        double updateAcceleration();

        size_t getN() const;
        double getL() const;
        double getRho() const;
        Eigen::Vector3d getX(size_t i) const;
        Eigen::Vector3d getV(size_t i) const;
        Eigen::Vector3d getA(size_t i) const;
        
    private:
        double L;
        double rho;
        double rcSquared{2.5};
        
        std::vector<Eigen::Vector3d> x;
        std::vector<Eigen::Vector3d> v;
        std::vector<Eigen::Vector3d> a;

        std::mt19937 engine;
};
#include "Model.icc"
#endif
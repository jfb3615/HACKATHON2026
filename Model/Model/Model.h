#ifndef Model_h
#define Model_h 1

#include <cmath>
#include <mutex>
#include <atomic>
#include <random>
#include <vector>
#include <numbers>
#include <iostream>
#include <Eigen/Dense>
#include <shared_mutex>

class Model {
    public:
        // Uniform random positions with velocities from Boltzmann distrubution with temperature T
        Model(double length, size_t N, double initial_temp, int seed=234);
        Model(size_t N, double rho, double initial_temp, int seed=234);
        
        // For Monte Carlo: Functions to change particle posisiton and energies
        // Returns change in total energy and updated position/velocity vectors
        std::pair<double, Eigen::Vector3d> move(size_t i, const Eigen::Vector3d &dx);
        std::pair<double, Eigen::Vector3d> kick(size_t i, const Eigen::Vector3d &dv);
        std::tuple<double, Eigen::Vector3d, Eigen::Vector3d> move_and_kick(size_t i, const Eigen::Vector3d &dx, const Eigen::Vector3d &dv);

        // For Molecular Dynamics: Functions to change all particle positions and velocities without recalculating energies
        void move(const std::vector<Eigen::Vector3d> &dxs);
        void kick(const std::vector<Eigen::Vector3d> &dvs);
        void move_and_kick(const std::vector<Eigen::Vector3d> &dxs, const std::vector<Eigen::Vector3d> &dvs);
        
        // Updates stored global energies and potentials for all particles
        void update();
        
        // Fetch energies and other useful values
        double kineticEnergy() const;
        double potentialEnergy() const;
        double totalEnergy() const;
        double virial() const;
        double temperature() const;
        double pressure() const;
        
        size_t getN() const;
        double getL() const;
        double getRho() const;
        Eigen::Vector3d getX(size_t i) const;
        Eigen::Vector3d getV(size_t i) const;
        Eigen::Vector3d getA(size_t i) const;
        std::vector<Eigen::Vector3d> getX() const;
        std::vector<Eigen::Vector3d> getV() const;
        std::vector<Eigen::Vector3d> getA() const;
        
    private:
        size_t N;
        double L;
        double rho;
        double rcSquared{6.25};

        double U;
        double K;
        double E;
        double V;
        double T;
        double P;

        std::vector<Eigen::VectorXd> Us;
        std::vector<Eigen::VectorXd> Vs;
        
        std::vector<Eigen::Vector3d> x;
        std::vector<Eigen::Vector3d> v;
        std::vector<Eigen::Vector3d> a;

        mutable std::shared_mutex mtx_N;
        mutable std::shared_mutex mtx_L;
        mutable std::shared_mutex mtx_rho;
        mutable std::shared_mutex mtx_rcSquared;
        
        mutable std::shared_mutex mtx_U;
        mutable std::shared_mutex mtx_K;
        mutable std::shared_mutex mtx_E;
        mutable std::shared_mutex mtx_V;
        mutable std::shared_mutex mtx_T;
        mutable std::shared_mutex mtx_P;

        mutable std::shared_mutex mtx_Us;
        mutable std::shared_mutex mtx_Vs;

        mutable std::shared_mutex mtx_x;
        mutable std::shared_mutex mtx_v;
        mutable std::shared_mutex mtx_a;
        
        std::mt19937 engine;
};
#include "Model.icc"
#endif

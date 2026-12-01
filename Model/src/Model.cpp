#include "Model/Model.h"

double epsilon{1.0};
double sigma{1.0};
double m{1.0};
double kB{1.0};
double tau{1.0};

std::uniform_real_distribution<double> u(0.0,1.0);

Eigen::Vector3d rVector(Eigen::Vector3d a, Eigen::Vector3d b) {
    return {a[0]-b[0], a[1]-b[1], a[2]-b[2]};
}

Eigen::Vector3d mod(Eigen::Vector3d vec, double n) {
    for (int i{0}; i < vec.size(); i++) {
        vec[i] -= n * std::floor(vec[i] / n);
    }
    return vec;
}

Model::Model(double length, size_t N, double initial_temp, int seed) : L{length}, rho{N/(L*L*L)}, rcSquared{length/4.0*length/4.0}, x(N), v(N), engine(seed) {
    std::gamma_distribution<double> gamma(1.5, kB*initial_temp); // Gamma distribution random numbers for drawing from maxwell boltzmann distrbution

    for (int i{0}; i < N; i++) {
        x[i] = {u(engine)*L, u(engine)*L, u(engine)*L}; // NEED TO UPDATE

        double speed{std::sqrt(2.0*gamma(engine)/m)}; // Speed drawn from maxwell botlzmann distrbution with temperature T
        double theta{2.0*std::numbers::pi*u(engine)};
        double cos_phi{2.0*u(engine)-1.0};
        double sin_phi{std::sqrt(1.0 - cos_phi*cos_phi)};
        Eigen::Vector3d vVec{sin_phi * std::cos(theta), sin_phi * std::sin(theta), cos_phi};
        v[i] = vVec*speed; // Random vector with magnitude v
    }

    updateAcceleration();
}

Model::Model(size_t N, double rho, double initial_temp, int seed) : Model(std::cbrt(N/rho), N, initial_temp, seed) {}

double Model::kineticEnergy() const {
    double total{0.0};
    for (Eigen::Vector3d velocity : v) {
        total += 0.5*m*(velocity.squaredNorm());
    }
    return total;
}

double Model::potentialEnergy() const {
    double total{0.0};
    for (int i{0}; i < x.size(); i++) {
        for (int j{0}; j < i; j++) {
            Eigen::Vector3d rVec{rVector(x[i], x[j])};
            rVec[0] -= L * std::round(rVec[0]/L);
            rVec[1] -= L * std::round(rVec[1]/L);
            rVec[2] -= L * std::round(rVec[2]/L);

            double rSquared{rVec.squaredNorm()};
            if (rSquared > rcSquared) continue;

            double b{std::pow(sigma*sigma/rSquared,3.0)};
            total += 4.0*epsilon*b*(b-1.0);
        }
    }
    return total;
}

double Model::totalEnergy() const {
    return kineticEnergy() + potentialEnergy();
}

double Model::virial() const {
    double total{0.0};
    for (int i{0}; i < x.size(); i++) {
        for (int j{0}; j < i; j++) {
            Eigen::Vector3d rVec{rVector(x[i], x[j])};
            rVec[0] -= L * std::round(rVec[0]/L);
            rVec[1] -= L * std::round(rVec[1]/L);
            rVec[2] -= L * std::round(rVec[2]/L);


            double rSquared{rVec.squaredNorm()};
            if (rSquared > rcSquared) continue;
            
            double b{std::pow(sigma*sigma/rSquared,3.0)};

            Eigen::Vector3d F{24.0*epsilon/rSquared * b * (2.0*b - 1.0) * rVec};

            total += rVec[0]*F[0] + rVec[1]*F[1] + rVec[2]*F[2];
        }
    }
    return -0.5*total;
}

std::pair<double, Eigen::Vector3d> Model::move(size_t i, const Eigen::Vector3d &dx) {
    double U0{potentialEnergy()}; // Optimize this to only go over particles near particle i
    x[i] += dx;
    x[i] = mod(x[i], L);
    return std::make_pair(potentialEnergy()-U0, x[i]);
}

std::pair<double, Eigen::Vector3d> Model::kick(size_t i, const Eigen::Vector3d &dv) {
    double dT{dv.squaredNorm() + v[i].dot(dv)};
    v[i] += dv;
    return std::make_pair(dT, v[i]);
}

std::tuple<double, Eigen::Vector3d, Eigen::Vector3d> Model::move_and_kick(size_t i, const Eigen::Vector3d &dx, const Eigen::Vector3d &dv) {
    std::pair<double, Eigen::Vector3d> a{move(i, dx)};
    std::pair<double, Eigen::Vector3d> b{kick(i, dv)};
    return std::make_tuple(a.first+b.first, a.second, b.second);
}

double Model::updateAcceleration() {
    a.assign(x.size(), {0.0, 0.0, 0.0});
    double total{0};
    for (int i{0}; i < x.size(); i++) {
        for (int j{0}; j < i; j++) {
            Eigen::Vector3d rVec{rVector(x[i], x[j])};
            rVec[0] -= L * std::round(rVec[0]/L);
            rVec[1] -= L * std::round(rVec[1]/L);
            rVec[2] -= L * std::round(rVec[2]/L);

            double rSquared{rVec.squaredNorm()};
            if (rSquared > rcSquared) continue;
            
            double b{std::pow(sigma*sigma/rSquared,3.0)};
            Eigen::Vector3d da{24.0*epsilon/rSquared * b * (2.0*b - 1.0) * rVec / m};

            total += 4.0*epsilon*b*(b-1.0);

            a[i] += da;
            a[j] -= da;
        }
    }
    return total;
}
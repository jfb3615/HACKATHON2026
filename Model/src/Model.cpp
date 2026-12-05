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

Model::Model(double length, size_t N, double initial_temp, int seed) : L{length}, N{N}, rho{N/(L*L*L)}, x(N), v(N), a(N), engine(seed) {
    // Gamma distribution random numbers for drawing from maxwell boltzmann distrbution
    std::gamma_distribution<double> gamma(1.5, kB*initial_temp);

    int n = 1;
    while (n*n*n < N) n++; // enough lattice sites for every particle
    for (int i{0}; i < N; i++) {
        int xi{i % n};
        int yi{(i/n) % n};
        int zi{i/n/n};
        x[i] = {xi*L/n, yi*L/n, zi*L/n};
        //x[i] = {u(engine)*L, u(engine)*L, u(engine)*L}; // Might need to update if potential diverges on initialization
        
        // Random velocity vector
        double theta{2.0*std::numbers::pi*u(engine)};
        double cos_phi{2.0*u(engine)-1.0};
        double sin_phi{std::sqrt(1.0 - cos_phi*cos_phi)};
        Eigen::Vector3d vVec{sin_phi * std::cos(theta), sin_phi * std::sin(theta), cos_phi};
        v[i] = vVec * std::sqrt(2.0*gamma(engine)/m); // Speed drawn from maxwell botlzmann distrbution with temperature T
    }

    update();
}

Model::Model(size_t N, double rho, double initial_temp, int seed) : Model(std::cbrt(N/rho), N, initial_temp, seed) {}

std::pair<double, Eigen::Vector3d> Model::move(size_t i, const Eigen::Vector3d &dx) {
    std::unique_lock lockU(mtx_U);
    std::unique_lock lockE(mtx_E);
    std::unique_lock lockV(mtx_V);
    std::unique_lock lockP(mtx_P);
    std::unique_lock lockUs(mtx_Us);
    std::unique_lock lockVs(mtx_Vs);
    std::unique_lock lockx(mtx_x);

    std::shared_lock lockL(mtx_L);
    std::shared_lock lockRc(mtx_rcSquared);
    const double bc{std::pow(sigma*sigma/rcSquared,3.0)};  // shifted so that u(rc) = 0
    
    double Ui0{Us[i].sum()};
    double Vi0{Vs[i].sum()};
    
    x[i] += dx;
    x[i] = mod(x[i], L);
    
    for (int j{0}; j < N; j++) {
        if (i == j) continue;
        Eigen::Vector3d rVec{rVector(x[i], x[j])};
        rVec[0] -= L * std::round(rVec[0]/L);
        rVec[1] -= L * std::round(rVec[1]/L);
        rVec[2] -= L * std::round(rVec[2]/L);
        
        double rSquared{rVec.squaredNorm()};
        if (rSquared > rcSquared) {
            Us[i][j] = 0;
            Us[j][i] = 0;
            Vs[i][j] = 0;
            Vs[j][i] = 0;
            continue;
        }
        
        double b{std::pow(sigma*sigma/rSquared,3.0)};
        Eigen::Vector3d da{24.0*epsilon/rSquared * b * (2.0*b - 1.0) * rVec / m};

        double dU{4.0*epsilon*(b*(b-1.0) - bc*(bc-1.0))};
        Us[i][j] = dU;
        Us[j][i] = dU;
        
        double dV{(rVec[0]*da[0] + rVec[1]*da[1] + rVec[2]*da[2])*m};
        Vs[i][j] = dV;
        Vs[j][i] = dV;
    }

    double dU{Us[i].sum()-Ui0};
    U += dU;
    E += dU;

    double dV{Vs[i].sum()-Vi0};
    V += dV;

    if (std::isinf(U)) std::cout << "Potential has diverged." << std::endl;

    P = N*T/(L*L*L) + V/(3.0*L*L*L); // V is the sum of r.F
    
    return std::make_pair(dU, x[i]);
}

std::pair<double, Eigen::Vector3d> Model::kick(size_t i, const Eigen::Vector3d &dv) {
    std::unique_lock lockK(mtx_K);
    std::unique_lock lockE(mtx_E);
    std::unique_lock lockT(mtx_T);
    std::unique_lock lockv(mtx_v);

    double dK{m*(v[i].dot(dv) + 0.5*dv.squaredNorm())};
    v[i] += dv;
    K += dK;
    E += dK;
    T = 2.0/3.0*K/N/kB;
    return std::make_pair(dK, v[i]);
}

std::tuple<double, Eigen::Vector3d, Eigen::Vector3d> Model::move_and_kick(size_t i, const Eigen::Vector3d &dx, const Eigen::Vector3d &dv) {
    std::pair<double, Eigen::Vector3d> a{move(i, dx)};
    std::pair<double, Eigen::Vector3d> b{kick(i, dv)};
    return std::make_tuple(a.first+b.first, a.second, b.second);
}

void Model::move(const std::vector<Eigen::Vector3d> &dxs) {
    std::unique_lock lockx(mtx_x);

    std::shared_lock lockN(mtx_N);
    std::shared_lock lockL(mtx_L);
    
    for (int i{0}; i < N; i++) {
        x[i] += dxs[i];
        x[i] = mod(x[i], L);
    }
}

void Model::kick(const std::vector<Eigen::Vector3d> &dvs) {
    std::unique_lock lockV(mtx_v);
    std::shared_lock lockN(mtx_N);
    for (int i{0}; i < N; i++) v[i] += dvs[i];
}

void Model::move_and_kick(const std::vector<Eigen::Vector3d> &dxs, const std::vector<Eigen::Vector3d> &dvs) {
    move(dxs);
    kick(dvs);
}

void Model::update() {
    std::unique_lock lockU(mtx_U);
    std::unique_lock lockK(mtx_K);
    std::unique_lock lockE(mtx_E);
    std::unique_lock lockV(mtx_V);
    std::unique_lock lockT(mtx_T);
    std::unique_lock lockP(mtx_P);
    std::unique_lock lockUs(mtx_Us);
    std::unique_lock lockVs(mtx_Vs);
    std::unique_lock lockx(mtx_x);
    std::unique_lock locka(mtx_a);
    
    std::shared_lock lockN(mtx_N);
    std::shared_lock lockL(mtx_L);
    std::shared_lock lockRc(mtx_rcSquared);
    const double bc{std::pow(sigma*sigma/rcSquared,3.0)};  // shifted so that u(rc) = 0
    std::shared_lock lockv(mtx_v);
    
    K = 0;
    U = 0;
    V = 0;
    a.assign(N, {0.0, 0.0, 0.0});
    Us.assign(N, Eigen::VectorXd::Zero(N));
    Vs.assign(N, Eigen::VectorXd::Zero(N));
    for (int i{0}; i < N; i++) {
        K += 0.5*m*v[i].squaredNorm();
        for (int j{0}; j < i; j++) {
            Eigen::Vector3d rVec{rVector(x[i], x[j])};
            rVec[0] -= L * std::round(rVec[0]/L);
            rVec[1] -= L * std::round(rVec[1]/L);
            rVec[2] -= L * std::round(rVec[2]/L);
            
            double rSquared{rVec.squaredNorm()};
            if (rSquared > rcSquared) continue;
            
            double b{std::pow(sigma*sigma/rSquared,3.0)};
            Eigen::Vector3d da{24.0*epsilon/rSquared * b * (2.0*b - 1.0) * rVec / m};
            
            a[i] += da;
            a[j] -= da;
            
            double dU{4.0*epsilon*(b*(b-1.0) - bc*(bc-1.0))};
            Us[i][j] = dU;
            Us[j][i] = dU;
            U += dU;
            
            double dV{(rVec[0]*da[0] + rVec[1]*da[1] + rVec[2]*da[2])*m};
            Vs[i][j] = dV;
            Vs[j][i] = dV;
            V += dV;
        }
    }
    
    if (std::isinf(U)) std::cout << "Potential has diverged." << std::endl;

    E = K + U;

    T = 2.0/3.0*K/N/kB;
    P = N*T/(L*L*L) + V/(3.0*L*L*L); // V is the sum of r.F
}
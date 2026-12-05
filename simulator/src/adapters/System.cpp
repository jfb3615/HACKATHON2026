#include "System.h"
#include "Model/Model.h"
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>
#include <string>

namespace {

double fold(double x, double L) {
    x -= L * std::floor(x / L);
    return x < L ? x : 0.0;
}

Eigen::Vector3d folded(const Eigen::Vector3d& r, double L) {
    return {fold(r[0], L), fold(r[1], L), fold(r[2], L)};
}

// Moves atom k of the Model to sites[k]. A site can be exactly where one of Model's own
// lattice atoms still sits (r = 0, U infinite), so all go a little aside first.
void placeAll(Model& model, const std::vector<Eigen::Vector3d>& sites) {
    const Eigen::Vector3d aside(0.0123, 0.0456, 0.0789);
    for (size_t k = 0; k < sites.size(); ++k) model.move(k, sites[k] + aside - model.getX(k));
    for (size_t k = 0; k < sites.size(); ++k) model.move(k, -aside);
}

}   // namespace

System::System(unsigned int nCells, double density, double temperature, unsigned int seed, Start start)
    : _n(4 * nCells * nCells * nCells), _seed(seed) {
    if (nCells == 0) throw std::invalid_argument("System: nCells must be at least 1");
    if (!(density > 0)) throw std::invalid_argument("System: the density must be positive");
    if (!(temperature > 0)) throw std::invalid_argument("System: the temperature must be positive");

    // Model has its own start (and Maxwell-Boltzmann velocities); the atoms are moved to ours
    _model = std::make_unique<Model>(size_t(_n), density, temperature, int(seed));
    const double L = boxLength();
    std::vector<Vector> sites;
    if (start == Start::FCC) {
        static const double BASIS[4][3] = {{0.0, 0.0, 0.0}, {0.5, 0.5, 0.0}, {0.5, 0.0, 0.5}, {0.0, 0.5, 0.5}};
        const double a = L / nCells;
        for (unsigned int ix = 0; ix < nCells; ++ix)
            for (unsigned int iy = 0; iy < nCells; ++iy)
                for (unsigned int iz = 0; iz < nCells; ++iz)
                    for (const double* b : BASIS) sites.emplace_back((ix + b[0] + 0.25) * a, (iy + b[1] + 0.25) * a, (iz + b[2] + 0.25) * a);
    } else {
        // random, none closer than 0.9 sigma to another (a gas only)
        const double CLOSEST2 = 0.9 * 0.9;
        std::mt19937_64 engine(seed + 7919u);
        std::uniform_real_distribution<double> uniform(0.0, L);
        for (unsigned int i = 0; i < _n; ++i) {
            bool placed = false;
            for (int t = 0; t < 10000 && !placed; ++t) {
                const Vector p(uniform(engine), uniform(engine), uniform(engine));
                placed = true;
                for (const Vector& q : sites)
                    if (minimumImage(p - q).squaredNorm() < CLOSEST2) {
                        placed = false;
                        break;
                    }
                if (placed) sites.push_back(p);
            }
            if (!placed) throw std::runtime_error("System: a random start does not fit at this density, use the FCC start");
        }
    }
    placeAll(*_model, sites);
    _stale = true;

    // no net momentum, exact temperature
    Vector mean = Vector::Zero();
    for (const Vector& v : velocities()) mean += v;
    mean /= _n;
    const std::vector<Vector> v = velocities();
    for (unsigned int i = 0; i < _n; ++i) setVelocity(i, v[i] - mean);
    rescale(temperature);
    computeForces();
}

System::~System() = default;

double System::boxLength() const {
    return _model->getL();
}

void System::sync() const {
    if (!_stale) return;
    _r = _model->getX();
    _v = _model->getV();
    for (Vector& r : _r) r = wrap(r);
    _stale = false;
}

const std::vector<System::Vector>& System::positions() const {
    sync();
    return _r;
}

const std::vector<System::Vector>& System::velocities() const {
    sync();
    return _v;
}

const std::vector<System::Vector>& System::forces() const {
    if (!_forcesValid) throw std::logic_error("System: the forces are out of date, call computeForces()");
    return _f;
}

System::Vector System::wrap(const Vector& r) const {
    return folded(r, boxLength());
}

System::Vector System::minimumImage(const Vector& d) const {
    const double L = boxLength();
    return Vector(d[0] - L * std::rint(d[0] / L), d[1] - L * std::rint(d[1] / L), d[2] - L * std::rint(d[2] / L));
}

System::Vector System::separation(unsigned int i, unsigned int j) const {
    return minimumImage(position(i) - position(j));
}

void System::setPosition(unsigned int i, const Vector& r) {
    _model->move(i, wrap(r) - position(i));
    _stale = true;
    _forcesValid = false;
}

void System::setVelocity(unsigned int i, const Vector& v) {
    _model->kick(i, v - velocity(i));
    _stale = true;
}

// Model::update recomputes energy, virial and accelerations from the positions
void System::computeForces() {
    _model->update();
    if (!std::isfinite(_model->potentialEnergy())) throw std::runtime_error("System: the potential energy is not finite");
    _f = _model->getA();   // m = 1
    _forcesValid = true;
    _stale = true;
}

System::Move System::tryMove(unsigned int i, const Vector& newPosition) const {
    const Vector before = position(i);
    const Vector shift = minimumImage(wrap(newPosition) - before);
    const double virialBefore = _model->virial();
    const double dU = _model->move(i, shift).first;
    const double virialAfter = _model->virial();
    _model->move(i, -shift);
    _stale = true;
    return Move{i, wrap(newPosition), dU, -0.5 * (virialAfter - virialBefore), 0};
}

void System::accept(const Move& move) {
    _model->move(move.index, minimumImage(move.position - position(move.index)));
    _stale = true;
    _forcesValid = false;
}

double System::kineticEnergy() const {
    double sum = 0;
    for (const Vector& v : velocities()) sum += v.squaredNorm();
    return 0.5 * sum;
}

double System::potentialEnergy() const {
    return _model->potentialEnergy();
}

double System::virial() const {
    return -0.5 * _model->virial();   // Model keeps sum r.F
}

double System::temperature() const {
    return 2.0 * kineticEnergy() / (3.0 * _n - 3.0);
}

double System::pressure(double temperature) const {
    return (_n * temperature - 2.0 / 3.0 * virial()) / volume();
}

long System::pairsInRange() const {
    const std::vector<Vector>& r = positions();
    long pairs = 0;
    for (unsigned int i = 0; i < _n; ++i)
        for (unsigned int j = 0; j < i; ++j)
            if (minimumImage(r[i] - r[j]).squaredNorm() < CUTOFF * CUTOFF) ++pairs;
    return pairs;
}

// Model shifts each pair inside the cutoff by -u(rc): add that back, then the tail beyond with g(r) = 1
double System::energyCorrection() const {
    const double rc3 = 1.0 / (CUTOFF * CUTOFF * CUTOFF), rc9 = rc3 * rc3 * rc3;
    return pairsInRange() * pairPotential(CUTOFF) + 8.0 / 3.0 * std::numbers::pi * _n * density() * (rc9 / 3.0 - rc3);
}

double System::virialCorrection() const {
    const double rc3 = 1.0 / (CUTOFF * CUTOFF * CUTOFF), rc9 = rc3 * rc3 * rc3;
    return -8.0 * std::numbers::pi * _n * density() * (2.0 / 3.0 * rc9 - rc3);
}

void System::rescale(double temperature) {
    const double now = this->temperature();
    if (!(now > 0)) throw std::logic_error("System: cannot rescale velocities that are all zero");
    const double factor = std::sqrt(temperature / now);
    const std::vector<Vector> v = velocities();
    for (unsigned int i = 0; i < _n; ++i) setVelocity(i, factor * v[i]);
}

// Model can't change its box, so a new one is made and the atoms moved into it
void System::setDensity(double density) {
    if (!(density > 0)) throw std::invalid_argument("System: the density must be positive");
    const std::vector<Vector> r = positions(), v = velocities();
    const double length = std::cbrt(_n / density), factor = length / boxLength();
    if (length < 2 * CUTOFF) throw std::runtime_error("System: the box would be narrower than twice the cutoff");
    auto fresh = std::make_unique<Model>(length, size_t(_n), 1.0, int(_seed));
    std::vector<Vector> sites(_n);
    for (unsigned int i = 0; i < _n; ++i) sites[i] = folded(factor * r[i], length);
    placeAll(*fresh, sites);
    for (unsigned int i = 0; i < _n; ++i) fresh->kick(i, v[i] - fresh->getV(i));
    _model = std::move(fresh);
    ++_generation;
    computeForces();
}

double System::pairPotential(double r) {
    const double ir6 = 1.0 / (r * r * r * r * r * r);
    return 4.0 * ir6 * (ir6 - 1.0);
}

double System::pairVirial(double r) {
    const double ir6 = 1.0 / (r * r * r * r * r * r);
    return 24.0 * ir6 * (2.0 * ir6 - 1.0);
}

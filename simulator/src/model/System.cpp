#include "System.h"
#include "Model/Model.h"
#include <cmath>
#include <numbers>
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

}   // namespace

System::System(unsigned int nCells, double density, double temperature, unsigned int seed, double, Start start)
    : _n(4 * nCells * nCells * nCells), _seed(seed) {
    if (nCells == 0) throw std::invalid_argument("System: nCells must be at least 1");
    if (!(density > 0)) throw std::invalid_argument("System: the density must be positive");
    if (!(temperature > 0)) throw std::invalid_argument("System: the temperature must be positive");

    // Model starts at random places (with its own Maxwell-Boltzmann velocities)
    _model = std::make_unique<Model>(size_t(_n), density, temperature, int(seed));
    if (start == Start::FCC) {
        static const double BASIS[4][3] = {{0.0, 0.0, 0.0}, {0.5, 0.5, 0.0}, {0.5, 0.0, 0.5}, {0.0, 0.5, 0.5}};
        const double a = boxLength() / nCells;
        unsigned int k = 0;
        for (unsigned int ix = 0; ix < nCells; ++ix)
            for (unsigned int iy = 0; iy < nCells; ++iy)
                for (unsigned int iz = 0; iz < nCells; ++iz)
                    for (const double* b : BASIS) {
                        const Vector site((ix + b[0] + 0.25) * a, (iy + b[1] + 0.25) * a, (iz + b[2] + 0.25) * a);
                        _model->move(k, site - _model->getX(k));
                        ++k;
                    }
    }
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

// beyond the cutoff with g(r) = 1; no shift to undo, Model doesn't shift
double System::energyCorrection() const {
    const double rc3 = 1.0 / (CUTOFF * CUTOFF * CUTOFF), rc9 = rc3 * rc3 * rc3;
    return 8.0 / 3.0 * std::numbers::pi * _n * density() * (rc9 / 3.0 - rc3);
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
    auto fresh = std::make_unique<Model>(length, size_t(_n), 1.0, int(_seed));
    for (unsigned int i = 0; i < _n; ++i) {
        fresh->move(i, folded(factor * r[i], length) - fresh->getX(i));
        fresh->kick(i, v[i] - fresh->getV(i));
    }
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

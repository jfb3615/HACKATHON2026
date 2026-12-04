// N atoms in a periodic box, on top of the Model package.
// cutoff 2.5 from Model, not shifted; virial() is -1/2 sum r.F
#ifndef SYSTEM_H
#define SYSTEM_H
#include <Eigen/Dense>
#include <memory>
#include <vector>

class Model;

class System {
public:
    using Vector = Eigen::Vector3d;

    enum class Start { FCC, RANDOM };

    struct Move {
        unsigned int index;
        Vector position;
        double dPotential;
        double dVirial;
        long dPairs;
    };

    // N = 4 nCells^3
    System(unsigned int nCells, double density, double temperature, unsigned int seed = 1,
           double cutoff = 3.0, Start start = Start::FCC);
    ~System();

    unsigned int size() const { return _n; }
    double boxLength() const;
    double volume() const { return boxLength() * boxLength() * boxLength(); }
    double density() const { return _n / volume(); }
    double cutoff() const { return CUTOFF; }

    // positions in [0, L)
    const Vector& position(unsigned int i) const { return positions()[i]; }
    const Vector& velocity(unsigned int i) const { return velocities()[i]; }
    const Vector& force(unsigned int i) const { return forces()[i]; }
    const std::vector<Vector>& positions() const;
    const std::vector<Vector>& velocities() const;
    const std::vector<Vector>& forces() const;

    Vector wrap(const Vector& r) const;
    Vector minimumImage(const Vector& d) const;
    Vector separation(unsigned int i, unsigned int j) const;

    // MD: after setPosition, computeForces before forces or energies
    void setPosition(unsigned int i, const Vector& r);
    void setVelocity(unsigned int i, const Vector& v);
    void computeForces();

    Move tryMove(unsigned int i, const Vector& newPosition) const;
    void accept(const Move& move);

    double kineticEnergy() const;
    double potentialEnergy() const;
    double virial() const;
    double temperature() const;                  // 2K / (3N - 3)
    double pressure(double temperature) const;   // N T / V - (2/3) virial / V
    long pairsInRange() const;

    double energyCorrection() const;
    double virialCorrection() const;

    void rescale(double temperature);
    void setDensity(double density);

    static double pairPotential(double r);
    static double pairVirial(double r);

    // for the MC adapter, which drives the Model directly
    Model& model() { return *_model; }
    unsigned long generation() const { return _generation; }   // goes up when setDensity makes a new Model
    void touch() { _stale = true; }                            // the Model has moved atoms

    static constexpr double CUTOFF = 2.5;

private:
    void sync() const;

    unsigned int _n;
    unsigned int _seed;
    std::unique_ptr<Model> _model;
    unsigned long _generation = 0;
    mutable std::vector<Vector> _r, _v;
    std::vector<Vector> _f;
    mutable bool _stale = true;
    bool _forcesValid = false;
};

#endif

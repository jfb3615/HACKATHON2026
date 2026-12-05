#include "../../Model/Model/Model.h"
#include "../MD/MD/MolecularDynamo.h"

#include <cmath>
#include <vector>

MolecularDynamo::MolecularDynamo(Model &model, double T, int seed)
    :model(model), targetT(T), engine(seed){

    const size_t N = model.getN();
    dxs.resize(N);
    dvs.resize(N);

    refreshAccelerations();

    if (T > 0.0) mode = Langevin;
    else         mode = None;
}

void MolecularDynamo::applyMove(const std::vector<Eigen::Vector3d> &d){
    const size_t N = model.getN();
    for (size_t i = 0; i < N; ++i) model.move(i, d[i]);
}

void MolecularDynamo::applyKick(const std::vector<Eigen::Vector3d> &d){
    const size_t N = model.getN();
    for (size_t i = 0; i < N; ++i) model.kick(i, d[i]);
}

void MolecularDynamo::refreshAccelerations(){
  model.update();
  a = model.getA();
}

bool MolecularDynamo::step(double deltaT){
    if (mode == Langevin) return stepLangevin(deltaT);
    else                  return stepVerlet(deltaT);
}

bool MolecularDynamo::stepVerlet(double deltaT){

    const size_t N = model.getN();
    if (a.size() != N) return false;

    for (size_t i = 0; i < N; ++i) dvs[i] = 0.5*deltaT*a[i];
    applyKick(dvs);

    const std::vector<Eigen::Vector3d> v = model.getV();
    for (size_t i = 0; i < N; ++i) dxs[i] = deltaT*v[i];
    applyMove(dxs);

    refreshAccelerations();

    for (size_t i = 0; i < N; ++i) dvs[i] = 0.5*deltaT*a[i];
    applyKick(dvs);

    if (mode == Rescale) setTemperature();

    sumK += model.kineticEnergy();
    sumW += model.virial();
    ++nAvg;

    return true;
}

bool MolecularDynamo::stepLangevin(double deltaT){

    const size_t N = model.getN();
    if (a.size() != N) return false;

    if (tau <= 0.0) return stepVerlet(deltaT);

    const double c1 = std::exp(-deltaT/tau);
    const double c2 = std::sqrt(targetT*(1.0 - c1*c1));

    for (size_t i = 0; i < N; ++i) dvs[i] = 0.5*deltaT*a[i];
    applyKick(dvs);

    {
        const std::vector<Eigen::Vector3d> v = model.getV();
        for (size_t i = 0; i < N; ++i) dxs[i] = 0.5*deltaT*v[i];
        applyMove(dxs);
    }

    {
        const std::vector<Eigen::Vector3d> v = model.getV();
        for (size_t i = 0; i < N; ++i) {
            Eigen::Vector3d xi(gauss(engine), gauss(engine), gauss(engine));
            dvs[i] = (c1 - 1.0)*v[i] + c2*xi;
        }
        applyKick(dvs);
    }

    {
        const std::vector<Eigen::Vector3d> v = model.getV();
        for (size_t i = 0; i < N; ++i) dxs[i] = 0.5*deltaT*v[i];
        applyMove(dxs);
    }

    refreshAccelerations();

    for (size_t i = 0; i < N; ++i) dvs[i] = 0.5*deltaT*a[i];
    applyKick(dvs);

    sumK += model.kineticEnergy();
    sumW += model.virial();
    ++nAvg;

    return true;
}

void MolecularDynamo::setTemperature(){

    const double T = temperature();
    if (T <= 0.0) return;

    const double lambda = std::sqrt(targetT/T);

    const size_t N = model.getN();
    const std::vector<Eigen::Vector3d> v = model.getV();
    for (size_t i = 0; i < N; ++i) dvs[i] = (lambda - 1.0)*v[i];
    applyKick(dvs);
}

double MolecularDynamo::temperature() const {
    const double N = double(model.getN());
    return 2.0*model.kineticEnergy()/(3.0*N - 3.0);
}

double MolecularDynamo::meanKineticEnergy() const {
    if (nAvg == 0) return 0.0;
    else           return sumK/double(nAvg);
}

double MolecularDynamo::meanVirial() const {
    if (nAvg == 0) return 0.0;
    else           return sumW/double(nAvg);
}

double MolecularDynamo::meanTemperature() const {
    const double N = double(model.getN());
    return 2.0*meanKineticEnergy()/(3.0*N - 3.0);
}

double MolecularDynamo::pressure() const {
    const double L = model.getL();
    const double V = L*L*L;
    const double N = double(model.getN());
    return N*meanTemperature()/V + meanVirial()/(3.0*V); // the virial of Model is the sum of r.F
}

size_t MolecularDynamo::nSamples() const { return nAvg; }

void MolecularDynamo::resetAverages(){
    sumK = 0.0; sumW = 0.0; nAvg = 0;
}

void MolecularDynamo::setThermostat(Thermostat t){ mode = t; }
MolecularDynamo::Thermostat MolecularDynamo::thermostat() const { return mode; }

void   MolecularDynamo::setRelaxationTime(double t){ tau = t; }
double MolecularDynamo::relaxationTime() const { return tau; }

void   MolecularDynamo::setTargetTemperature(double T){ targetT = T; }
double MolecularDynamo::targetTemperature() const { return targetT; }

#ifndef MD_h
#define MD_h 1
 
#include <random>
#include <vector>
#include <Eigen/Dense>
 
class Model;
 
class MolecularDynamo {

public:
 
  enum Thermostat { None, Rescale, Langevin };
 
  MolecularDynamo(Model& physicalSystem, double T, int seed = 234);
 
  // Take a step in time:
  bool step(double deltaT);
 
  double temperature() const;
  double meanTemperature() const;
  double meanKineticEnergy() const;
  double meanVirial() const;
  double pressure() const;
 
  size_t nSamples() const;
  void   resetAverages();
 
  void       setThermostat(Thermostat t);
  Thermostat thermostat() const;
 
  void   setRelaxationTime(double tau);
  double relaxationTime() const;
 
  void   setTargetTemperature(double T);
  double targetTemperature() const;
 
 private:
  Model& model;
  double targetT;
 
  std::vector<Eigen::Vector3d> a;
  std::vector<Eigen::Vector3d> dxs, dvs;
 
  double sumK{0.0};
  double sumW{0.0};
  size_t nAvg{0};
 
  Thermostat mode{None};
  double     tau{1.0};
 
  std::mt19937                     engine;
  std::normal_distribution<double> gauss{0.0, 1.0};
 
  void applyMove(const std::vector<Eigen::Vector3d> &dxs);
  void applyKick(const std::vector<Eigen::Vector3d> &dvs);
  void refreshAccelerations();
 
  bool stepVerlet(double deltaT);
  bool stepLangevin(double deltaT);
 
  void setTemperature();
 
};
#endif

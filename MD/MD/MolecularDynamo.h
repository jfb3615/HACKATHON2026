#ifndef MD_h
#define MD_h 1
class Model;
class MolecularDynamo {
  public:
  // Constructs the MolecularDynamo for a physicals system
  // at a specified energy E  
  MolecularDynamo(Model& physicalSystem, double T);

  // Take a step in time:
  bool step(double deltaT);

 private:
  Model& model;
  double targetT;

    // change the energy:
  void updateEnergy();

  // seek desiredTemperature:
  void setTemperature();

  
};
#endif

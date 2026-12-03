#include "../../Model/Model/Model.h"
#include "../MD/MD/MolecularDynamo.h"

#include <iomanip>
#include <iostream>
#include <vector>


MolecularDynamo::MolecularDynamo(Model &model, double T)
    :model(model), targetT(T){
}

bool MolecularDynamo::step(double deltaT){
    return true;
}

///Model is the input for the model
/// h is the time step desired
/// nSteps is the number of steps
void runMD(Model &model, double h, int nSteps){

    const size_t N = model.getN();
    const double L = model.getL();
    const double V = L*L*L;

    //We begin by setting the starting position and velocity
    std::vector<Eigen::Vector3d> dxs(N), dvs(N);

    //Then we get the accelleration from those positions and velocity
    model.update();
    std::vector<Eigen::Vector3d> a = model.getA();

    //This loop implements the Verlet velocity method from 18.3, with methods from Model.
    for (int step=0; step<nSteps;++step){
        for(size_t i= 0; i<N; ++i) dvs[i]=0.5*h*a[i];
        model.kick(dvs);

        const std::vector<Eigen::Vector3d> v = model.getV();
        for (size_t i = 0; i<N; ++i) dxs[i]=h*v[i];
        model.move(dxs);

        model.update();
        a = model.getA();

        for (size_t i = 0; i<N; ++i) dvs[i] = 0.5*h*a[i];
        model.kick(dvs);

        const double K = model.kineticEnergy();
        const double U = model.potentialEnergy();
        const double W = model.virial();

        const double T = 2.0*K/(3.0*double(N)-3.0);
    }
}

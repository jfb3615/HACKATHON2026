#include "Correlator.h"

//Converts the displacement vector between two particles to the displacement vector to the minimum image particle
Eigen::Vector3d minImage(Eigen::Vector3d vec, double boxSize) {
    for (int i{0}; i < vec.size(); i++) {
        vec[i] -= boxSize * std::round(vec[i] / boxSize);
    }
    return vec;
}

Correlator::Correlator(const Model& model): L{model.getL()}, NConfigs{0},
                                            numberDensity("Pair Correlation",100,0.0,sqrt(3.0)*model.getL()/2.0) {
    int N = model.getN();
    double L = model.getL();
    NConfigs += N*(N-1)/2.0;

    double binSpacing = sqrt(3.0)*model.getL()/2.0/100.;
    
    //loop over the pairs, find the minimum image distance and dump into n(r) histogram
    for(int i=0; i<N; i++){
        for(int j=0; j<i; j++){
            Eigen::Vector3d rVector = (model.getX(i) - model.getX(j));
            double r = minImage(rVector,L).norm();
            numberDensity.accumulate(r,1.0/(4.0*M_PI*r*r*binSpacing));
        }
    }
}

Correlator::Correlator(double l, int nBins):  L{l}, NConfigs{0},
                                            numberDensity("Pair Correlation",nBins,0.0, sqrt(3.0)*l/2.0) {
}

void Correlator::addModel(const Model& model){
    int N = model.getN();
    double L = model.getL();
    NConfigs += N*(N-1)/2;

    double binSpacing = sqrt(3.0)*model.getL()/2.0/100.;

    for(int i=0; i<N; i++){
        for(int j=0; j<i; j++){
            Eigen::Vector3d rVector = (model.getX(i) - model.getX(j));
            double r = minImage(rVector,L).norm();
            numberDensity.accumulate(r,1.0/(4.0*M_PI*r*r*binSpacing));
        }
    }
}

const Hist1D& Correlator::getCounts() {
    return numberDensity;
}

Hist1D Correlator::getPairCorrelation() {
    //Returns g(r) = V n(r) / Nconfigs
    Hist1D g = numberDensity;
    g*= L*L*L/NConfigs;
    return g;
}
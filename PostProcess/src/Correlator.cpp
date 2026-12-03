#include "Correlator.h"

Eigen::Vector3d minImage(Eigen::Vector3d vec, double boxSize) {
    for (int i{0}; i < vec.size(); i++) {
        vec[i] -= boxSize * std::round(vec[i] / boxSize);
    }
    return vec;
}

Correlator::Correlator(const Model& model): Ntotal{0}, L{model.getL()}, NConfigs{0},
                                            histogram("Pair Correlation",100,0.0,sqrt(3.0)*model.getL()/2.0) {
    int N = model.getN();
    double L = model.getL();
    Ntotal += N;
    NConfigs += N*(N-1)/2.0;

    double binSpacing = sqrt(3.0)*model.getL()/2.0/100.;

    for(int i=0; i<N-1; i++){
        for(int j=0; j<i; j++){
            Eigen::Vector3d rVector = (model.getX(i) - model.getX(j));
            double r = minImage(rVector,L).norm();
            histogram.accumulate(r,1.0/(4.0*M_PI*r*r*binSpacing));
        }
    }
}



void Correlator::addModel(const Model& model){
    int N = model.getN();
    double L = model.getL();
    NConfigs += N*(N-1)/2;
    Ntotal += N;

    double binSpacing = sqrt(3.0)*model.getL()/2.0/100.;

    for(int i=0; i<N-1; i++){
        for(int j=0; j<i; j++){
            Eigen::Vector3d rVector = (model.getX(i) - model.getX(j));
            double r = minImage(rVector,L).norm();
            histogram.accumulate(r,1.0/(4.0*M_PI*r*r*binSpacing));
        }
    }
}

const Hist1D& Correlator::getCounts() {
    return histogram;
}

Hist1D Correlator::getPairCorrelation() {
    Hist1D g = histogram;
    g*= L*L*L/NConfigs;
    return g;
}


int Correlator::getNtotal() {return Ntotal;}

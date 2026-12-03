#ifndef Correlator_h
#define Correlator_h

#include "Model/Model.h"
#include "QatDataAnalysis/Hist1D.h"

#include <vector>
#include <cmath>

class Correlator{
    public:
        Correlator(const Model&);
        void addModel(const Model&);
        const Hist1D& getCounts(); //n(r)
        Hist1D getPairCorrelation(); //g(r)

        int getNtotal();
    
    private:
        Hist1D histogram;
        int Ntotal;
        int NConfigs;
        double binSpacing;
        double L;
};

#endif
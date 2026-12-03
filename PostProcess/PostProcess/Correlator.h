#ifndef Correlator_h
#define Correlator_h

#include "Model/Model.h"
#include "QatDataAnalysis/Hist1D.h"

#include <vector>
#include <cmath>

class Correlator{
    public:
        //Constructs the correlator given a model
        Correlator(const Model&);
        
        //Constructs the correlator given the size of the box
        Correlator(double L, int nBins);

        //Adding model extracts the positions of the particles and dumps the minimum image distances into the number density function
        void addModel(const Model&);

        const Hist1D& getCounts(); //Outputs n(r) number density function(r)
        Hist1D getPairCorrelation(); //Outputs g(r) pair correlation function(r)
    
    private:
        Hist1D numberDensity; //n(r)
        int NConfigs; //The number of pairs counted by the correlator
        double L; //Size of the box
};

#endif
#include "Model/Model.h"
#include <iostream>

int main() {
    double L{100.0};
    unsigned int N{1000};
    double T{1.0};
    
    Model system(L, N, T);

    std::cout << 2.0/3.0*system.kineticEnergy()/N << std::endl;

    return 0;
}
// One moment of a run with everything needed to draw it
#ifndef FRAME_H
#define FRAME_H
#include "Simulation.h"
#include "System.h"
#include <string>
#include <vector>

struct Frame {
    Sample sample;                          // the observables at this moment
    double boxLength = 0;
    std::vector<System::Vector> positions;
    std::vector<float> speed2;              // v^2 of every atom
    std::vector<float> travel;              // how far every atom has moved over the last few t0, in sigma
    std::vector<unsigned char> neighbours;  // atoms within 1.35 sigma of every atom
    std::vector<float> g;                   // pair correlation function around this moment
    double gBin = 0.025;                    // its bin width in sigma

    unsigned int atoms() const { return static_cast<unsigned int>(positions.size()); }
};

// A film in one binary file
void writeFrames(const std::string& path, const std::vector<Frame>& frames);
std::vector<Frame> readFrames(const std::string& path);

// The same film as text in the extended XYZ format, which OVITO, VMD and ASE play
void writeFramesAsXYZ(const std::string& path, const std::vector<Frame>& frames);

#endif

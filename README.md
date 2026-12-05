# HACKATHON2026

This repository contains a directory structure for the Computational Physics 2026 Hackathon.

I am encouraging the following distribution of labor (really that's a misnomer, pleasure is what we are actually distributing here.. ) 

* Nathan :       The Model
* Shalini:       Markov Chain Monte Carlo (MC)
* Lucas  :       Molecular Dynamics (MD)
* Youssef:       Post-processing
* Jiaqi  :       Integration (one big program to control the whole workflow) 
* Elias  :       Visualization
* Francis:       Summary report

On Monday Nov 30 you will find me (project manager) in my office to help with any preparation work you need to. 

A directory structure for this work can be found in this repository, and CMakeLists.txt files have been prepared to build all the code you will put there. Source code goes in the src subdirectories, include files in those named directories next to the src directories. 
The CMakeLists.txt will need tweaking if you like with packages besides Eigen.  

# To build the code

* cd HACKATHON2026
* mkdir build
* cd build
* cmake ..
* make


So far, only the library libModule.so is built, because that is the only package which has been populated (by Nate) so far.  Others will be added to the build by the Project Manager as code is added. 

# To run the program

After the build, `./build/bin/argon` opens the simulator from the top of the repository
(`./bin/argon` if you built inside `build`). How to use it is in simulator/README.md.

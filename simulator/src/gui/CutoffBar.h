// The interaction range, the 2.5 sigma cutoff, as a white bar along the front bottom edge of the 3D view
#ifndef CUTOFFBAR_H
#define CUTOFFBAR_H

class MoleculeScene;
class SoSeparator;
class SoCoordinate3;

class CutoffBar {
public:
    CutoffBar();
    ~CutoffBar();
    CutoffBar(const CutoffBar&) = delete;
    CutoffBar& operator=(const CutoffBar&) = delete;

    SoSeparator* node() const { return _node; }
    // along the front bottom edge of what the scene shows, a little below it
    void place(const MoleculeScene& scene);

private:
    SoSeparator* _node;
    SoCoordinate3* _points;
};

#endif

// The atoms in their box, for the 3D view
#ifndef MOLECULESCENE_H
#define MOLECULESCENE_H
#include <Eigen/Dense>
#include <array>
#include <vector>

class SoNode;
class SoSeparator;
class SoSphere;
class SoCube;
class SoTranslation;
class SoMaterial;
class SoCoordinate3;

class MoleculeScene {
public:
    using Colour = std::array<float, 3>;   // r, g, b in 0..1

    MoleculeScene();
    ~MoleculeScene();
    MoleculeScene(const MoleculeScene&) = delete;
    MoleculeScene& operator=(const MoleculeScene&) = delete;

    SoSeparator* root() const { return _root; }

    // positions in [0, L)
    void showAtoms(const std::vector<Eigen::Vector3d>& positions, double boxLength);

    // the picture is fitted to the largest box shown, or to this length (0: follow)
    void setReferenceLength(double length);
    void forgetScale();
    double referenceLength() const { return _reference > 0 ? _reference : _largest; }

    // one colour per atom; empty for the plain look
    void colourAtoms(const std::vector<Colour>& colours);

    void setAtomRadius(double radius);   // sigma
    double atomRadius() const;

    void setBoxColour(const Colour& colour);

    // the probed atom (-1: none) and the way it has come
    void select(int atom);
    int selected() const { return _selected; }
    void setTrail(const std::vector<Eigen::Vector3d>& positions);
    int trailPieces() const;

    // scale bar in sigma: a round number of nm, at most half of what is shown
    double scaleBar() const { return _bar; }
    static double roundLength(double nanometres);
    void setScaleBarShown(bool shown);   // drawn unless turned off

    // the atom at a pixel of a picture, -1 for none
    int pick(SoNode* scene, int width, int height, int x, int y, double radius = 4.0) const;

    void setBrightness(double brightness);
    double brightness() const { return _brightness; }

    // periodic images: boxes per side (1, 3, 5, ...)
    void setImages(int boxesASide);
    int images() const { return int(_side); }

    unsigned int atoms() const { return _atoms; }
    double boxLength() const { return _boxLength; }

    // this scene with a camera and lights; the caller unrefs it
    SoSeparator* withCamera(double azimuth = 32.0, double elevation = 22.0) const;

private:
    void placeBar();
    void buildAtoms(unsigned int n);
    void resizeBox(double L);
    void placeImages();
    void paintAtoms();

    // _root -> _images -> one copy of _cell per periodic image -> box + _atomNodes
    //       -> _trail, _barNode (added only once they have points: an empty
    //          line set crashes Coin when it is drawn)
    SoSeparator* _cell = nullptr;
    SoSeparator* _atomNodes = nullptr;      // one separator per atom: material, translation, sphere
    SoSeparator* _images = nullptr;
    SoSeparator* _trail = nullptr;
    SoSeparator* _barNode = nullptr;
    SoCoordinate3* _barPoints = nullptr;
    SoSphere* _sphere = nullptr;            // shared by every atom
    SoCube* _box = nullptr;
    SoTranslation* _boxCentre = nullptr;
    SoMaterial* _boxMaterial = nullptr;
    std::vector<SoTranslation*> _translations;
    std::vector<SoMaterial*> _materials;
    std::vector<Colour> _colours;           // as handed over, before brightness
    double _imagesFor = -1;                 // box length the images were placed for
    unsigned int _imagesSide = 0;

    SoSeparator* _root = nullptr;
    double _bar = 0;
    bool _barShown = true;
    double _brightness = 1.0;
    int _selected = -1;
    int _trailPieces = 0;
    unsigned int _side = 1;
    unsigned int _atoms = 0;
    double _radius = 0.5;
    double _boxLength = 0;
    double _reference = 0;
    double _largest = 0;
};

#endif

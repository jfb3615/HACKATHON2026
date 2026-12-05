// The stage: one moment of a simulation shown from every side at once
#ifndef STAGEPANEL_H
#define STAGEPANEL_H
#include "AtomColours.h"
#include "Frame.h"
#include "PhaseDiagramWidget.h"
#include <QImage>
#include <QWidget>
#include <memory>
#include <vector>

class Chart;
class MoleculeScene;
class MoleculeViewer;
class CutoffBar;
class OffscreenRenderer;
class QLabel;
class QStackedLayout;

class StagePanel : public QWidget {
    Q_OBJECT

public:
    explicit StagePanel(QWidget* parent = nullptr);
    ~StagePanel() override;

    // The atoms are shown either by a live Open Inventor viewer
    void setViewer(MoleculeViewer* viewer);
    void drawOffScreen();
    void setCamera(double azimuth, double elevation);
    bool hasViewer() const { return _viewer != nullptr; }

    void setColouring(Colouring colouring);
    Colouring colouring() const { return _colouring; }

    // The line of text above the atoms
    void setCaption(const QString& caption);
    QString caption() const;

    // Begin a new picture of the atoms
    void newScale();
    // while the box is taken to a new density the probe leaves no trail
    void setBoxChanging(bool changing);
    // the view fitted again to a box that has shrunk since the scale was set
    void fitBox(double boxLength);
    // Draw the periodic images of the box round it
    void setImages(int boxesASide);
    // The probe: one atom singled out (its number, from 0; -1 for none)
    void setProbe(int atom);
    // Whether the pressure is being held back: too soon after a start or a jump of the temperature
    bool settling() const { return _settling; }
    int probe() const { return _probe; }
    // Whether the way the system has come is drawn on the phase diagram, or only where it is now
    void setTrackShown(bool shown);
    bool trackShown() const { return _trackShown; }
    // The charts beside the phase diagram (g(r), energy, order)
    void setChartsShown(bool shown);
    bool chartsShown() const { return _chartsShown; }
    // The length of the white scale bar in the picture, in nanometres (0 before there are atoms)
    double scaleBar() const;
    // Whether the column invites a double click (not in a film)
    void setProbeOffered(bool offered);
    const std::vector<Eigen::Vector3d>& trail() const { return _trail; }
    int trailShown() const;           // pieces of the path drawn in the picture
    QWidget* pictureWidget() const;
    QWidget* probeColumn() const;     // the column of the probed atom, with RELEASE under its values
    QRectF releaseArea() const;       // where RELEASE is in that column, once it has been drawn
    // The same double click, at a place in the picture drawn off screen
    int pickInPicture(double across, double down);

    // Let the atoms stand back, drawn at a quarter of their brightness
    void setAtomsDimmed(bool dimmed);
    bool atomsDimmed() const { return _dimmed; }

    // The path through the phase diagram and along the two lower charts
    void clearPath();
    void addToPath(const Frame& frame);
    // from frame `from` up to and including frame `upTo`
    void setPath(const std::vector<Frame>& frames, size_t upTo, size_t from = 0);

    // A second system at the same state, Monte Carlo next to molecular dynamics
    void setCompanion(const Frame& frame);
    void clearCompanion();
    bool hasCompanion() const { return _hasCompanion; }

    // The moment to show
    void showFrame(const Frame& frame);

    // Other systems to mark on the phase diagram, small, behind the path
    void setOthers(const std::vector<PhaseDiagramWidget::Track>& others);

    PhaseDiagramWidget* diagram() { return _diagram; }
    // Where the atoms and the strip of readings are, in the panel's coordinates
    QRect atomsArea() const;
    QRect readingsArea() const;

    // The structure seen in the atoms of a frame: crystalline, dense and disordered
    static QString describe(const Frame& frame);

    // What the other atoms do to one atom of a frame
    struct Felt {
        Eigen::Vector3d force = Eigen::Vector3d::Zero();
        double energy = 0;
    };
    static Felt felt(const Frame& frame, size_t atom, double cutoff = System::CUTOFF);

signals:
    void probed(int atom);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct Point {
        double temperature, density, potential, pressure, order, neighbours, wanted;
        unsigned long step = 0;
    };
    class Readouts;
    class ColourScale;
    class ProbeLine;
    void followProbe(const Frame& frame);

    void redrawPath();
    void drawAtoms(const Frame& frame);

    MoleculeViewer* _viewer = nullptr;
    std::unique_ptr<CutoffBar> _cutoff;             // drawn with _scene
    std::unique_ptr<MoleculeScene> _scene;          // for pictures without a screen
    std::unique_ptr<OffscreenRenderer> _renderer;
    double _azimuth = 32.0, _elevation = 22.0;
    QLabel* _picture;
    QStackedLayout* _atoms;
    QLabel* _caption;
    int _images = 1;
    bool _dimmed = false;
    int _probe = -1;
    ProbeLine* _probeLine;
    std::vector<Eigen::Vector3d> _trail;      // where the probed atom has been, oldest first
    unsigned long _trailStep = 0;             // the step of the last place in it
    bool _trailBegun = false;
    bool _boxChanging = false;
    QString _title;             // the caption as it was given; it is shown in capitals
    ColourScale* _scale;
    PhaseDiagramWidget* _diagram;
    Chart* _structure;
    Chart* _energy;
    Chart* _order;
    Readouts* _readouts;
    Colouring _colouring = Colouring::SPEED;
    std::vector<Point> _path;
    std::vector<PhaseDiagramWidget::Track> _others;
    double _pressure = 0;       // smoothed for the readout
    bool _chartsShown = true;
    bool _trackShown = true;
    bool _settling = false;     // too soon after a start or a jump for a mean to be worth showing
    double _scatter = 0;        // how far single moments lie from that mean
    struct Beside {
        unsigned long step;
        double wanted, density, potential;
    };
    bool _hasCompanion = false;
    Frame _companion;
    std::vector<Beside> _beside;   // the last moments of the companion
};

#endif

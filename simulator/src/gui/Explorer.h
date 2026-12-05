// The live view: one simulation that never ends, shown on the stage, and steered by hand
#ifndef EXPLORER_H
#define EXPLORER_H
#include "Frame.h"
#include "Run.h"
#include "RunConfig.h"
#include "StagePanel.h"
#include <QWidget>
#include <memory>
#include <string>
#include <vector>

class MoleculeViewer;
class Intro;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QHBoxLayout;
class QLabel;
class QProcess;
class QPushButton;
class QSlider;
class QTemporaryDir;
class QTimer;

class Explorer : public QWidget {
    Q_OBJECT

public:
    explicit Explorer(QWidget* parent = nullptr);
    ~Explorer() override;

    // The atoms are drawn by this viewer (made after SoQt::init()) ...
    void setViewer(MoleculeViewer* viewer);
    // ... or, where there is no screen, as pictures made off screen
    void drawOffScreen();

    StagePanel* stage() { return _stage; }
    const Run* run() const { return _run.get(); }
    const std::vector<Frame>& film() const { return _film; }
    bool playing() const { return _playing; }       // a process is being played

    // Start afresh at this state; from the atoms of a final.xyz if a file is named
    void startAt(double density, double temperature, const QString& caption, const QString& file = QString());
    // Start afresh from the atoms an earlier run has left in a final.xyz
    bool startFrom(const QString& file);
    // 256, 500 or 864 atoms from the next start on; starts afresh at once
    void setAtoms(int atoms);
    int atoms() const;
    // Hold a pressure (in MPa) instead of a density: the box follows
    void setPressureHeld(bool held, double megapascal);
    bool pressureHeld() const;
    // Which methods run live. With both, Monte Carlo runs beside the molecular dynamics at
    // the same state; with one, the live system runs it. One of them is always on.
    void setDynamics(bool dynamics);
    void setAlongside(bool alongside);
    const Run* shadow() const { return _shadow.get(); }
    // Start afresh and play a process (see processNames())
    void play(const std::string& process);
    // Take the system that is running to another state
    void steer(double density, double temperature);
    void setSpeed(double stepsPerSecond);
    // Follow one atom (from 0); -1 lets it go
    void setProbe(int atom);
    void setPaused(bool paused);
    // The film as a file of frames
    void saveFilm(const QString& path);
    bool filmBeingMade() const;
    // Show a film that was saved before
    bool openFilm(const QString& path);
    // Run the film forwards from where the slider stands
    void setReplaying(bool replaying);
    bool replaying() const { return _replaying; }
    // The frame of the film that the stage shows
    int filmPosition() const;
    // Leave the film and show the simulation as it is at this moment
    void backToNow();
    // Wipe the path off the phase diagram and the charts; it starts again from now
    void clearTrack();
    // The introduction that runs over the page when the window opens
    Intro* intro() { return _intro; }

    // What the timer does thirty times a second
    void tick();

private:
    void buildControls();
    void syncSliders(double density, double temperature);
    void lookBack();
    int centralAtom() const;
    void showWhere();
    static double densityOf(int slider);
    static int sliderOf(double density);

    void steerRun(double density, double temperature);
    void startShadow();
    void restart();

    StagePanel* _stage;
    Intro* _intro = nullptr;
    std::vector<QHBoxLayout*> _rows;   // the bar, then SIMULATION, DISPLAY, RECORD
    QWidget* _advanced;                // the three that are brought out on demand
    QPushButton* _more;
    std::unique_ptr<Run> _run;
    std::unique_ptr<Run> _shadow;      // Monte Carlo at the same state, if asked for
    std::unique_ptr<QTemporaryDir> _scratch;   // where the atoms are handed from one run to the other
    unsigned int _cells = 4;
    std::vector<Frame> _film;
    int _ticks = 0;
    bool _following = true;        // the stage shows the present, not a moment of the film
    bool _replaying = false;       // the film is running forwards
    bool _pausedToLookBack = false; // the simulation waits because the recording is being looked at
    bool _opened = false;          // the film on the stage comes from a file
    size_t _trackFrom = 0;         // the frame of the film at which the path on the stage begins

    // a process being played: where it starts, where it ends, how long it takes
    bool _playing = false;
    RunConfig _script;
    unsigned long _holdSteps = 0;

    QProcess* _filmMaker = nullptr;   // the animate program at work

    QTimer* _timer;
    QLabel* _status;
    QPushButton* _pause;
    QSlider* _speed;
    QLabel* _speedLabel;
    QComboBox* _colouring;
    QComboBox* _atoms;
    QCheckBox* _hold;
    QDoubleSpinBox* _bar;
    QCheckBox* _dynamics;
    QLabel* _where;
    unsigned long _rateStep = 0;       // where the reading of the rate was last taken
    double _rateSeconds = 0;
    QCheckBox* _alongside;
    QComboBox* _images;
    QPushButton* _probe;
    QSlider* _temperature;
    QLabel* _temperatureLabel;
    QSlider* _density;
    QLabel* _densityLabel;
    QSlider* _timeline;
    QPushButton* _replay;
    QPushButton* _live;
};

#endif

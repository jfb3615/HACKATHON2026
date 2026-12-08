// The window that brings configuration, simulation, analysis and visualization together
#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "Frame.h"
#include "Results.h"
#include "RunConfig.h"
#include "RunManager.h"
#include <QColor>
#include <QMainWindow>
#include <future>
#include <memory>
#include <vector>

class Explorer;
class Intro;
class QAction;
class QLabel;
class QSlider;
class QTabWidget;
class QTableWidget;
class QTimer;
class QToolBar;
class SeriesPlot;
class StagePanel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    // How the atoms are drawn on the two stages
    void addMoleculeView();
    void drawOffScreen();

    RunManager& manager() { return _manager; }
    QTabWidget* pages() const { return _pages; }      // Explore, Experiments
    QTabWidget* tabs() const { return _tabs; }        // the tabs of Experiments
    Explorer* explorer() const { return _explorer; }

    // The introduction to the bench: five steps over its bar, list and tabs
    Intro* benchIntro() const { return _benchIntro; }
    void setIntroductions(bool on) { _introduce = on; }
    void introduceBenchOnce();   // if introductions are on, the bench is shown and it has not been done yet
    StagePanel* processStage() const { return _processStage; }

    // Adds a run to the table
    bool addRun(const RunConfig& config);
    void addRuns(const std::vector<RunConfig>& configs);
    bool loadConfigFile(const QString& path);

    int selectedRun() const;       // row in the table, -1 if there are no runs
    void selectRun(int row);

    // Everything the timer does, at once and for all tabs
    void refresh();

    // Writes the same files as argonbatch into a folder
    void saveResultsTo(const QString& folder);

public slots:
    void newRun();
    void editRun(int row);
    void addHackathonRuns();
    void addProcessRuns();
    void startAll();
    void pauseOrResume();
    void stopAll();
    void removeSelected();
    void restartSelected();
    std::vector<int> selectedRows() const;   // in order, only rows that have a run
    void fillRow(int row);
    void openConfig();
    void saveConfig();
    void saveResults();

private slots:
    void tick();

private:
    // What the window keeps for each run, in the same order as the manager
    struct Track {
        std::vector<Sample> samples;   // copied from the run, a little more at each tick
        std::vector<Frame> frames;     // the same for the frames of a process
        QColor colour;
        Summary summary;
        bool summarized = false;
    };

    void buildToolBar();
    void buildTable();
    void buildTabs();
    void fetch();                  // copy the new samples of every run
    void updateTable();
    void updateStatus();
    void updateSeries();
    void updateRdf();
    void updateAutocorrelation();
    void updateProcess();
    void updateResults();
    void summarizeInBackground();
    void waitForSummaries();
    void report(const QString& problem);

    RunManager _manager;
    std::vector<Track> _tracks;
    std::future<std::vector<Summary>> _summaries;   // being worked out in another thread
    int _ticks = 0;

    QTabWidget* _pages;
    Explorer* _explorer;
    QToolBar* _bar;
    QTableWidget* _table;
    QTabWidget* _tabs;
    QTimer* _timer;
    QAction* _pauseAction;
    QAction* _startAction = nullptr;
    QAction* _removeAction = nullptr;
    QAction* _restartAction = nullptr;
    QWidget* _addButton = nullptr;
    QWidget* _fileButton = nullptr;
    Intro* _benchIntro = nullptr;
    bool _introduce = false;        // whether the bench introduces itself when first opened
    bool _introduced = false;
    QLabel* _status;

    std::unique_ptr<SeriesPlot> _temperaturePlot, _energyPlot, _pressurePlot, _extraPlot, _rdfPlot, _correlationPlot;
    QWidget* _seriesTab;
    QWidget* _rdfTab;
    QWidget* _correlationTab;
    QWidget* _processTab;
    QWidget* _resultsTab;
    QLabel* _seriesLabel;
    QLabel* _correlationLabel;
    QTableWidget* _results;
    StagePanel* _processStage;
    QSlider* _processSlider;
    QLabel* _processLabel;
    bool _processFollows = true;      // the stage shows the newest frame, not one picked with the slider
    bool _viewers = false;
};

#endif

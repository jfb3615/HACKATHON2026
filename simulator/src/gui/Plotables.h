// Things to plot that Qat does not have
#ifndef PLOTABLES_H
#define PLOTABLES_H
#include "QatPlotting/Plotable.h"
#include <QBrush>
#include <QColor>
#include <QFont>
#include <QPen>
#include <QPointF>
#include <QRectF>
#include <QString>
#include <utility>
#include <vector>

// A line through points, cut off at the edge of the plot
struct PlotCurve : public Plotable {
    std::vector<QPointF> points;
    QPen pen;
    bool fading = false;     // the start of the line is drawn fainter than its end

    const QRectF& rectHint() const override;
    void describeYourselfTo(AbsPlotter* plotter) const override;

private:
    mutable QRectF _hint;
};

// A filled region with these corners
struct PlotRegion : public Plotable {
    std::vector<QPointF> corners;
    QBrush brush;
    // Instead of one colour, a blend from left to right: colours at these x
    std::vector<std::pair<double, QColor>> blend;

    const QRectF& rectHint() const override;
    void describeYourselfTo(AbsPlotter* plotter) const override;

private:
    mutable QRectF _hint;
};

// One point made visible
struct PlotMarker : public Plotable {
    enum class Shape {
        DOT,        // a dot of one colour
        BEACON,     // a dot with a halo: where the system is now
        DIAMOND,    // an outlined diamond: a state that has a name
        RING        // a ring with four ticks: where the system is being sent
    };
    QPointF at;
    QColor colour;
    Shape shape = Shape::DOT;
    double size = 8;         // the diameter of the dot; the rest follows from it
    bool shown = true;

    const QRectF& rectHint() const override;
    void describeYourselfTo(AbsPlotter* plotter) const override;

private:
    mutable QRectF _hint;
};

// A word or two
struct PlotLabel : public Plotable {
    QPointF at;
    QString text;
    QColor colour;
    QFont font;
    Qt::Alignment anchor = Qt::AlignCenter;
    QPointF offset;          // pixels; y downwards
    bool shown = true;
    bool inside = true;      // cut off at the edge of the plot

    const QRectF& rectHint() const override;
    void describeYourselfTo(AbsPlotter* plotter) const override;

private:
    mutable QRectF _hint;
};

// What lies behind the curves of a dark plot
struct PlotBackdrop : public Plotable {
    QColor panel, grid, frame;
    std::vector<double> xLines, yLines;

    const QRectF& rectHint() const override;
    void describeYourselfTo(AbsPlotter* plotter) const override;

private:
    mutable QRectF _hint;
};

#endif

// The introduction to the live view: a short tour that runs when the window opens
#ifndef INTRO_H
#define INTRO_H
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QString>
#include <functional>
#include <vector>

class QLabel;
class QPushButton;
class QVariantAnimation;
class QWidget;

class Intro : public QObject {
    Q_OBJECT

public:
    // What the visitor can do that a step may be waiting for
    enum class Event { NONE, STEERED, PROCESS };

    struct Step {
        QString title, text;
        QString task;                       // what to do, if the step waits for something
        Event waitsFor = Event::NONE;
        std::function<QRect()> where;       // the part of the page it is about, in the page's coordinates
    };

    // The tour is drawn over `page`, which stays in charge of everything else
    Intro(QWidget* page, std::vector<Step> steps);

    // A part of the page the card must not cover (see place())
    void keepClear(std::function<QRect()> where) { _keepClear = std::move(where); }
    QRect cardArea() const;

    void start();
    void next();
    void skip();
    bool active() const { return _active; }
    int step() const { return _step; }
    int steps() const { return int(_steps.size()); }

    // The page says what has just been done on it
    void happened(Event event);

signals:
    // The tour is at this step now; -1 when it is over
    void at(int step);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    class Veil;
    void show(int step);
    void place();
    void follow();

    QWidget* _page;
    std::vector<Step> _steps;
    std::function<QRect()> _keepClear;
    bool _active = false;
    int _step = 0;
    Veil* _veil;
    QWidget* _card;
    QPoint _cardAt;                // in the page's coordinates
    QWidget* _watched = nullptr;   // the window the page is in
    QLabel* _count;
    QLabel* _title;
    QLabel* _text;
    QLabel* _task;
    QPushButton* _next;
    QVariantAnimation* _move;      // the lit part travelling from one step to the next
};

#endif

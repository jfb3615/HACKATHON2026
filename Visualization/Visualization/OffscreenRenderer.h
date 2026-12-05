// Draws the scene into a picture without a window
#ifndef OFFSCREENRENDERER_H
#define OFFSCREENRENDERER_H
#include <QColor>
#include <QImage>

class SoNode;
class SoOffscreenRenderer;

class OffscreenRenderer {
public:
    OffscreenRenderer(int width, int height);
    ~OffscreenRenderer();
    OffscreenRenderer(const OffscreenRenderer&) = delete;
    OffscreenRenderer& operator=(const OffscreenRenderer&) = delete;

    QImage render(SoNode* scene, const QColor& background = Qt::white);

    int width() const { return _width; }
    int height() const { return _height; }

private:
    int _width, _height;
    SoOffscreenRenderer* _gl = nullptr;   // draws at twice the size, for smooth edges
};

#endif

// Draws the scene into a picture without a window (Visualization package)
#include "OffscreenRenderer.h"
#include "Theme.h"
#include <QPainter>
#include <Inventor/SbColor.h>
#include <Inventor/SbViewportRegion.h>
#include <Inventor/SoDB.h>
#include <Inventor/SoOffscreenRenderer.h>
#include <Inventor/actions/SoGLRenderAction.h>
#include <Inventor/nodes/SoSeparator.h>
#include <cstring>
#ifdef ARGON_OFFSCREEN_QT
#include <Inventor/C/glue/gl.h>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#endif

namespace {
constexpr int OVERSAMPLE = 2;   // drawn at twice the size and scaled down: smooth edges

#ifdef ARGON_OFFSCREEN_QT
// Coin's own off-screen drawing on macOS needs CGL pbuffers, which current
// Macs no longer give. Instead Coin draws into a framebuffer of a hidden
// Qt OpenGL context, through the hooks it has for exactly this.
struct QtTarget {
    QOpenGLContext context;
    QOffscreenSurface surface;
    QOpenGLFramebufferObject* frame = nullptr;
    unsigned int width = 0, height = 0;
    QOpenGLContext* previous = nullptr;
    QSurface* previousSurface = nullptr;
};

cc_glglue_offscreen_data createTarget(unsigned int width, unsigned int height) {
    auto* t = new QtTarget;
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(2, 1);   // Coin draws with the fixed-function pipeline
    format.setDepthBufferSize(24);
    t->context.setFormat(format);
    t->surface.setFormat(format);
    t->surface.create();
    t->width = width;
    t->height = height;
    if (!t->context.create() || !t->surface.isValid()) {
        delete t;
        return nullptr;
    }
    return t;
}

SbBool makeTargetCurrent(cc_glglue_offscreen_data data) {
    auto* t = static_cast<QtTarget*>(data);
    t->previous = QOpenGLContext::currentContext();
    t->previousSurface = t->previous ? t->previous->surface() : nullptr;
    if (!t->context.makeCurrent(&t->surface)) return false;
    if (!t->frame) {
        QOpenGLFramebufferObjectFormat format;
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        t->frame = new QOpenGLFramebufferObject(int(t->width), int(t->height), format);
    }
    return t->frame->bind();
}

void reinstateTarget(cc_glglue_offscreen_data data) {
    auto* t = static_cast<QtTarget*>(data);
    if (t->frame) t->frame->release();
    if (t->previous) t->previous->makeCurrent(t->previousSurface);
    else t->context.doneCurrent();
}

void destroyTarget(cc_glglue_offscreen_data data) {
    auto* t = static_cast<QtTarget*>(data);
    if (t->frame && t->context.makeCurrent(&t->surface)) {
        delete t->frame;   // needs its own context current
        t->context.doneCurrent();
    }
    delete t;
}

void useQtForOffscreen() {
    static cc_glglue_offscreen_cb_functions hooks = {createTarget, makeTargetCurrent, reinstateTarget, destroyTarget};
    static bool done = false;
    if (done) return;
    done = true;
    cc_glglue_context_set_offscreen_cb_functions(&hooks);
}
#endif
}   // namespace

OffscreenRenderer::OffscreenRenderer(int width, int height) : _width(width), _height(height) {
    SoDB::init();
#ifdef ARGON_OFFSCREEN_QT
    useQtForOffscreen();
#endif
    _gl = new SoOffscreenRenderer(SbViewportRegion(short(OVERSAMPLE * width), short(OVERSAMPLE * height)));
    _gl->setComponents(SoOffscreenRenderer::RGB);
    _gl->getGLRenderAction()->setTransparencyType(SoGLRenderAction::SORTED_OBJECT_BLEND);

    // find out now whether there is OpenGL to draw with; without it every
    // picture is the background with a note, and the rest of the window still works
    auto* nothing = new SoSeparator;
    nothing->ref();
    const bool works = _gl->render(nothing);
    nothing->unref();
    if (!works) {
        delete _gl;
        _gl = nullptr;
    }
}

OffscreenRenderer::~OffscreenRenderer() {
    delete _gl;
}

QImage OffscreenRenderer::render(SoNode* scene, const QColor& background) {
    QImage picture(_width, _height, QImage::Format_RGB32);
    picture.fill(background);
    if (!scene) return picture;
    if (!_gl) {
        QPainter painter(&picture);
        painter.setPen(Theme::FAINT);
        painter.setFont(Theme::caps(9));
        painter.drawText(picture.rect(), Qt::AlignCenter, "THE ATOMS CANNOT BE DRAWN HERE\n\nNO OPENGL");
        return picture;
    }

    _gl->setBackgroundColor(SbColor(float(background.redF()), float(background.greenF()), float(background.blueF())));
    if (!_gl->render(scene)) return picture;

    // OpenGL's rows run from the bottom up
    const int w = OVERSAMPLE * _width, h = OVERSAMPLE * _height;
    const unsigned char* pixels = _gl->getBuffer();
    QImage large(w, h, QImage::Format_RGB888);
    for (int row = 0; row < h; ++row)
        std::memcpy(large.scanLine(h - 1 - row), pixels + size_t(row) * size_t(w) * 3, size_t(w) * 3);
    return large.scaled(_width, _height, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                .convertToFormat(QImage::Format_RGB32);
}

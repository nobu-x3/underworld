#pragma once

#include <QWidget>
#include <SDL3/SDL.h>
#include <SDL3/SDL_video.h>
#include <render_platform.h>

class SLevelView : public QWidget {
    Q_OBJECT

public:
    explicit SLevelView(QWidget *parent = nullptr);
    ~SLevelView();

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
   QPaintEngine* paintEngine() const override;

private:
    void init_renderer();
    void render_frame();

private:
    SDL_Window *m_SdlWindow {nullptr};
    /* GPU_Target *target {nullptr}; */
    bool m_Initialized = false;
	RenderDevice *m_RenderDevice {nullptr};
	GraphicsPipeline *m_GfxPipeline {nullptr};
	Viewport m_Viewport;
    QSize m_LastSize;
};

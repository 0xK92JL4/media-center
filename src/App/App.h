/*┌───────────────────────────────────────────────────────────────────────────┐*/
/*│                                                                           │*/
/*│  App.h                                                  ▒▒▒▒    ▒▒▒▒      │*/
/*│                                                         ▒▒▒▒    ▒▒▒▒      │*/
/*│  By: 0xK92JL4                                               ▒▒▒▒          │*/
/*│                                                           ▒▒▒▒▒▒▒▒        │*/
/*│  Created: 2026/10/26 11:45:40 by 0xK92JL4                 ▒▒▒▒▒▒▒▒        │*/
/*│  Updated: 2026/11/10 15:18:54 by 0xK92JL4                 ▒▒    ▒▒        │*/
/*│                                                                           │*/
/*└───────────────────────────────────────────────────────────────────────────┘*/

#pragma once

#include "Scene/Scene.h"
#include "Status/Status.h"
#include "Sdl.h"
#include <memory>
#include <string>

class App
{
    private:
        struct SdlContext
        {
            SdlContext();
            ~SdlContext();
            SdlContext(const SdlContext&) = delete;
            SdlContext& operator=(const SdlContext&) = delete;
        };

        void initWindow();
        void initRenderer();
        void loadScene(int menu);
        void setColor(unsigned rgb) const;

        void perform(Action a);
        void events();
        void update();
        void draw();

        int                             _menu = 1;
        SdlContext                      _sdl;
        WindowPtr                       _window;
        RendererPtr                     _renderer;
        std::unique_ptr<Scene>          _scene;
        std::unique_ptr<StatusSource>   _status;
        bool                            _running = true;

        float _k = 1.0f;

        std::string _theme;
        std::string _seen;
        Uint32      _lastPoll = 0;
        unsigned    _bg = 0;

        void pollTheme();
        void onResize();

    public:
        explicit App(int menu);

        void run();
};

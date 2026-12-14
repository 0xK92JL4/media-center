/*┌───────────────────────────────────────────────────────────────────────────┐*/
/*│                                                                           │*/
/*│  App.h                                                  ▒▒▒▒    ▒▒▒▒      │*/
/*│                                                         ▒▒▒▒    ▒▒▒▒      │*/
/*│  By: 0xK92JL4                                               ▒▒▒▒          │*/
/*│                                                           ▒▒▒▒▒▒▒▒        │*/
/*│  Created: 2026/10/26 11:45:40 by 0xK92JL4                 ▒▒▒▒▒▒▒▒        │*/
/*│  Updated: 2026/11/12 09:59:52 by 0xK92JL4                 ▒▒    ▒▒        │*/
/*│                                                                           │*/
/*└───────────────────────────────────────────────────────────────────────────┘*/

#pragma once

#include "Scene/Scene.h"
#include "Status/Status.h"
#include "Sdl.h"
#include "Theme/Theme.h"
#include <filesystem>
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
        std::unique_ptr<Scene> makeScene(int menu, const Theme& theme) const;
        void setColor(unsigned rgb) const;

        void perform(Action a);
        void events();
        void update();
        void draw();

        int                             _menu = 1;
        SdlContext                      _sdl;
        WindowPtr                       _window;
        RendererPtr                     _renderer;
        std::unique_ptr<Theme>          _theme;
        std::unique_ptr<Scene>          _scene;
        std::unique_ptr<StatusSource>   _status;
        bool                            _running = true;

        float _k = 1.0f;

        std::filesystem::path          _themePath;
        std::filesystem::file_time_type _themeMtime{};
        Uint32                         _lastThemePoll = 0;
        unsigned                       _bg = 0;

        void pollTheme();
        void onResize();

    public:
        explicit App(int menu);

        void run();
};

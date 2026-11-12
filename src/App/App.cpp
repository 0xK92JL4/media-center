/*┌───────────────────────────────────────────────────────────────────────────┐*/
/*│                                                                           │*/
/*│  App.cpp                                                ▒▒▒▒    ▒▒▒▒      │*/
/*│                                                         ▒▒▒▒    ▒▒▒▒      │*/
/*│  By: 0xK92JL4                                               ▒▒▒▒          │*/
/*│                                                           ▒▒▒▒▒▒▒▒        │*/
/*│  Created: 2026/10/26 11:45:25 by 0xK92JL4                 ▒▒▒▒▒▒▒▒        │*/
/*│  Updated: 2026/11/12 10:01:24 by 0xK92JL4                 ▒▒    ▒▒        │*/
/*│                                                                           │*/
/*└───────────────────────────────────────────────────────────────────────────┘*/

#include "App.h"

#include "Scene/HomeMenuScene.h"
#include "Scene/ExtraMenuScene.h"

#include <csignal>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <csignal>

extern char** environ;

namespace
{
    volatile std::sig_atomic_t g_reload = 0;
    void onUsr1(int) { g_reload = 1; }

    constexpr int WINDOW_W = 1920;
    constexpr int WINDOW_H = 1080;
    constexpr int TEX_W    = 1920;
    constexpr int TEX_H    = 1080;

    void spawn(char* const argv[])
    {
        pid_t pid;
        int rc = posix_spawnp(&pid, argv[0], nullptr, nullptr, argv, environ);
        if (rc != 0)
        {
            std::fprintf(stderr, "spawn %s: %s\n", argv[0], std::strerror(rc));
        }
    }

    std::string readTheme()
    {
        std::ifstream f("build/themes/current");
        std::string s;
        f >> s;
        return s;
    }

    unsigned readBg(const std::string& theme)
    {
        std::ifstream f("build/themes/" + theme + "/bg");
        std::string s;
        if (!(f >> s) || s.size() < 2)
            throw std::runtime_error("cannot read bg of theme " + theme);
        return std::strtoul(s.c_str() + 1, nullptr, 16);
    }
}

App::SdlContext::SdlContext()
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        throw SdlError("SDL_Init");
    }
}

App::SdlContext::~SdlContext()
{
    SDL_Quit();
}

App::App(int menu)
{
    _status = std::make_unique<SysfsStatusSource>();

    _theme = readTheme();
    if (_theme.empty())
        throw std::runtime_error("no theme selected (build/themes/current)");
    Scene::setTheme(_theme);

    initWindow();
    initRenderer();
    loadScene(menu);
}

void App::initWindow()
{
    struct sigaction sa{};
    sa.sa_handler = onUsr1;
    sigaction(SIGUSR1, &sa, nullptr);

    _window.reset(SDL_CreateWindow("menu", SDL_WINDOWPOS_CENTERED,
                                   SDL_WINDOWPOS_CENTERED, WINDOW_W, WINDOW_H,
                                   SDL_WINDOW_FULLSCREEN_DESKTOP |
                                   SDL_WINDOW_ALLOW_HIGHDPI));
    if (!_window)
    {
        throw SdlError("SDL_CreateWindow");
    }
}

void App::initRenderer()
{
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    _renderer.reset(SDL_CreateRenderer(_window.get(), -1,
                                       SDL_RENDERER_ACCELERATED |
                                       SDL_RENDERER_PRESENTVSYNC));
    if (!_renderer)
    {
        throw SdlError("SDL_CreateRenderer");
    }
    SDL_RenderSetLogicalSize(_renderer.get(), TEX_W, TEX_H);
}

void App::loadScene(int menu)
{
    const unsigned bg = readBg(_theme);

    std::unique_ptr<Scene> next;

    if (menu == 1)
        next = std::make_unique<HomeMenuScene>(_renderer.get());
    else
        next = std::make_unique<ExtraMenuScene>(_renderer.get());

    _scene = std::move(next);
    _menu  = menu;
    _k     = OutputScale(_renderer.get());
    _bg    = bg;
}

void App::onResize()
{
    const float k = OutputScale(_renderer.get());
    if (std::fabs(k - _k) > 0.01f)
    {
        loadScene(_menu);
    }
}

void App::setColor(unsigned rgb) const
{
    SDL_SetRenderDrawColor(_renderer.get(),
                           (rgb >> 16) & 0xff, (rgb >> 8) & 0xff, rgb & 0xff, 255);
}

void App::run()
{
    while (_running)
    {
        events();
        update();
        draw();
    }
}

void App::perform(Action a)
{
    switch (a)
    {
        case Action::ToggleMenu:
            loadScene(_menu == 1 ? 2 : 1);
            break;

        case Action::Exit:
            _running = false;
            break;

        case Action::Shutdown:
        {
            char* argv[] = { (char*)"systemctl", (char*)"poweroff", nullptr };
            spawn(argv);
            _running = false;
            break;
        }

        case Action::Browser:
        {
            char* argv[] = { (char*)"firefox", (char*)"--kiosk", nullptr };
            spawn(argv);
            break;
        }

        case Action::Search:
        case Action::Continue:
        case Action::Library:
            std::fprintf(stderr, "Not implemented %d\n", static_cast<int>(a));
            break;

        case Action::None:
            break;
    }
}

void App::pollTheme()
{
    if (!g_reload)
        return;
    g_reload = 0;

    const std::string t = readTheme();
    if (t.empty() || t == _theme)
        return;

    const std::string old = _theme;
    try
    {
        _theme = t;
        Scene::setTheme(t);
        loadScene(_menu);
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "theme %s: %s\n", t.c_str(), e.what());
        _theme = old;
        Scene::setTheme(old);
    }
}

void App::events()
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
    {
        if (e.type == SDL_QUIT)
        {
            _running = false;
        }
        else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)
        {
            _running = false;
        }
        else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
        {
            Action a = _scene->hit(e.button.x, e.button.y);
            if (a != Action::None)
            {
                perform(a);
                break;
            }
        }
        else if (e.type == SDL_MOUSEMOTION)
        {
            _scene->hover(e.motion.x, e.motion.y);
        }
        else if (e.type == SDL_WINDOWEVENT &&
                e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
        {
            onResize();
        }
    }
}

void App::update()
{
    while (waitpid(-1, nullptr, WNOHANG) > 0) {}
    pollTheme();
    _scene->setStatus(_status->poll());
    _scene->update();
}

void App::draw()
{
    setColor(_bg);
    SDL_RenderClear(_renderer.get());
    _scene->draw(_renderer.get());
    SDL_RenderPresent(_renderer.get());
}

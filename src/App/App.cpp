/*┌───────────────────────────────────────────────────────────────────────────┐*/
/*│                                                                           │*/
/*│  App.cpp                                                ▒▒▒▒    ▒▒▒▒      │*/
/*│                                                         ▒▒▒▒    ▒▒▒▒      │*/
/*│  By: 0xK92JL4                                               ▒▒▒▒          │*/
/*│                                                           ▒▒▒▒▒▒▒▒        │*/
/*│  Created: 2026/10/26 11:45:25 by 0xK92JL4                 ▒▒▒▒▒▒▒▒        │*/
/*│  Updated: 2026/12/14 12:19:15 by 0xK92JL4                 ▒▒    ▒▒        │*/
/*│                                                                           │*/
/*└───────────────────────────────────────────────────────────────────────────┘*/

#include "App.h"

#include "Scene/HomeMenuScene.h"
#include "Scene/ExtraMenuScene.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <spawn.h>
#include <system_error>
#include <utility>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace
{
    constexpr int WINDOW_W = 1920;
    constexpr int WINDOW_H = 1080;
    constexpr int TEX_W    = 1920;
    constexpr int TEX_H    = 1080;
    constexpr Uint32 THEME_POLL_INTERVAL_MS = 100;

    void spawn(char* const argv[])
    {
        pid_t pid;
        int rc = posix_spawnp(&pid, argv[0], nullptr, nullptr, argv, environ);
        if (rc != 0)
        {
            std::fprintf(stderr, "spawn %s: %s\n", argv[0], std::strerror(rc));
        }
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
    : _themePath(Theme::configPath())
{
    _status = std::make_unique<SysfsStatusSource>();
    _theme = std::make_unique<Theme>(_themePath);
    _themeMtime = std::filesystem::last_write_time(_themePath);

    initWindow();
    initRenderer();
    loadScene(menu);
    _lastThemePoll = SDL_GetTicks();
}

void App::initWindow()
{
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

std::unique_ptr<Scene> App::makeScene(int menu, const Theme& theme) const
{
    if (menu == 1)
        return std::make_unique<HomeMenuScene>(_renderer.get(), theme);
    return std::make_unique<ExtraMenuScene>(_renderer.get(), theme);
}

void App::loadScene(int menu)
{
    std::unique_ptr<Scene> next = makeScene(menu, *_theme);

    _scene = std::move(next);
    _menu  = menu;
    _k     = OutputScale(_renderer.get());
    _bg    = _theme->background();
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
    const Uint32 now = SDL_GetTicks();
    if (now - _lastThemePoll < THEME_POLL_INTERVAL_MS)
        return;
    _lastThemePoll = now;

    std::error_code ec;
    const auto modified = std::filesystem::last_write_time(_themePath, ec);
    if (ec || modified == _themeMtime)
        return;

    try
    {
        auto nextTheme = std::make_unique<Theme>(_themePath);

        if (*nextTheme == *_theme)
        {
            _themeMtime = modified;
            return;
        }

        auto nextScene = makeScene(_menu, *nextTheme);

        _theme.swap(nextTheme);
        _scene.swap(nextScene);
        _bg = _theme->background();
        _k = OutputScale(_renderer.get());
        _themeMtime = modified;

        std::fprintf(stderr, "Loaded theme: %s\n", _theme->name().c_str());
    }
    catch (const std::exception& e)
    {
        _themeMtime = modified;
        std::fprintf(stderr, "theme reload rejected: %s\n", e.what());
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

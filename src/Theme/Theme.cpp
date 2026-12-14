#include "Theme.h"

#include "Texture/TextureTemplates.hpp"

#include <yaml-cpp/yaml.h>

#include <cstdlib>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace
{
    constexpr std::string_view SVG_PLACEHOLDER = "#facade";
    constexpr std::string_view BATTERY_OUTER = "#fade01";
    constexpr std::string_view BATTERY_INNER = "#fade02";

    using Colors = std::unordered_map<std::string, std::string>;

    bool isHexColor(const std::string& value)
    {
        if (value.size() != 7 || value.front() != '#')
            return false;

        for (std::size_t i = 1; i < value.size(); ++i)
        {
            const char c = value[i];
            if (!((c >= '0' && c <= '9') ||
                  (c >= 'a' && c <= 'f') ||
                  (c >= 'A' && c <= 'F')))
            {
                return false;
            }
        }
        return true;
    }

    bool isThemeName(const std::string& name)
    {
        if (name.empty())
            return false;

        for (const char c : name)
        {
            if (!((c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-'))
            {
                return false;
            }
        }
        return true;
    }

    Colors parseColors(const YAML::Node& node, const std::string& location)
    {
        if (!node.IsMap())
            throw std::runtime_error(location + " must be a mapping");

        Colors colors;
        for (const auto& entry : node)
        {
            if (!entry.first.IsScalar())
                throw std::runtime_error(location + ": color keys must be strings");

            const std::string key = entry.first.as<std::string>();
            if (!entry.second.IsScalar())
            {
                throw std::runtime_error(location + "." + key +
                                         ": expected a quoted #RRGGBB color");
            }

            const std::string value = entry.second.as<std::string>();
            if (!isHexColor(value))
            {
                throw std::runtime_error(location + "." + key +
                                         ": expected a quoted #RRGGBB color, got " +
                                         value);
            }
            colors[key] = value;
        }
        return colors;
    }

    bool endsWith(const std::string& value, const std::string& suffix)
    {
        return value.size() >= suffix.size() &&
               value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
    }

    bool replaceAll(std::string& source, std::string_view from,
                    const std::string& to)
    {
        bool replaced = false;
        std::size_t pos = 0;
        while ((pos = source.find(from.data(), pos, from.size())) != std::string::npos)
        {
            source.replace(pos, from.size(), to);
            pos += to.size();
            replaced = true;
        }
        return replaced;
    }

    std::string assetKey(std::string_view assetPath)
    {
        const std::string path(assetPath);
        std::string key = fs::path(path).stem().string();
        if (key == "menu_home" || key == "menu_extra")
            key = "menu_txt";
        return key;
    }

    bool isBatteryAsset(const std::string& key)
    {
        return key == "battery_20" || key == "battery_40" ||
               key == "battery_60" || key == "battery_80" ||
               key == "battery_100";
    }

    unsigned parseRgb(const std::string& color)
    {
        return static_cast<unsigned>(std::stoul(color.substr(1), nullptr, 16));
    }
}

Theme::Theme(const fs::path& configPath)
{
    if (!fs::is_regular_file(configPath))
        throw std::runtime_error("theme config not found: " + configPath.string());

    YAML::Node config;
    try
    {
        config = YAML::LoadFile(configPath.string());
    }
    catch (const YAML::Exception& e)
    {
        throw std::runtime_error("invalid theme YAML " + configPath.string() +
                                 ": " + e.what());
    }

    if (!config.IsMap())
        throw std::runtime_error("theme config root must be a mapping");

    const YAML::Node defaultsNode = config["default"];
    const YAML::Node themesNode = config["themes"];
    if (!defaultsNode.IsMap())
        throw std::runtime_error("missing or invalid 'default' mapping");
    if (!themesNode.IsMap() || themesNode.size() == 0)
        throw std::runtime_error("missing 'themes' mapping or no themes defined");

    const Colors defaults = parseColors(defaultsNode, "default");
    std::unordered_map<std::string, Colors> themes;
    std::string firstTheme;

    for (const auto& entry : themesNode)
    {
        if (!entry.first.IsScalar())
            throw std::runtime_error("theme names must be strings");

        const std::string themeName = entry.first.as<std::string>();
        if (!isThemeName(themeName))
            throw std::runtime_error("invalid theme name: " + themeName);
        if (!entry.second.IsMap())
        {
            throw std::runtime_error("theme '" + themeName +
                                     "' must be a mapping");
        }
        if (firstTheme.empty())
            firstTheme = themeName;
        themes.emplace(themeName,
                       parseColors(entry.second, "themes." + themeName));
    }

    const YAML::Node selectedNode = config["current_theme"];
    if (selectedNode.IsDefined() && !selectedNode.IsScalar())
        throw std::runtime_error("'current_theme' must be a theme name");

    _name = selectedNode.IsDefined() ? selectedNode.as<std::string>() : firstTheme;
    const auto selected = themes.find(_name);
    if (selected == themes.end())
    {
        throw std::runtime_error("'current_theme' references undefined theme: " +
                                 _name);
    }

    _colors = defaults;
    for (const auto& entry : selected->second)
        _colors[entry.first] = entry.second;

    _background = parseRgb(requiredColor("bg"));

    for (const auto& asset : media_center::embedded::svgAssets)
        (void)svg(asset.path);
}

fs::path Theme::configPath()
{
    const char* xdgConfigHome = std::getenv("XDG_CONFIG_HOME");
    if (xdgConfigHome && *xdgConfigHome)
        return fs::path(xdgConfigHome) / "media-center" / "theme.yml";

    const char* home = std::getenv("HOME");
    if (!home || !*home)
        throw std::runtime_error("HOME is not set; cannot locate theme.yml");

    return fs::path(home) / ".config" / "media-center" / "theme.yml";
}

const std::string& Theme::name() const noexcept
{
    return _name;
}

unsigned Theme::background() const noexcept
{
    return _background;
}

std::string Theme::requiredColor(const std::string& key) const
{
    const auto direct = _colors.find(key);
    if (direct != _colors.end())
        return direct->second;

    if (endsWith(key, "_hover"))
    {
        const auto hover = _colors.find("hover");
        if (hover != _colors.end())
            return hover->second;
    }
    if (endsWith(key, "_icon") || endsWith(key, "_txt") ||
        endsWith(key, "_hover"))
    {
        const auto accent = _colors.find("accent");
        if (accent != _colors.end())
            return accent->second;
    }
    if (endsWith(key, "_bg"))
    {
        const auto surface = _colors.find("surface");
        if (surface != _colors.end())
            return surface->second;
    }

    throw std::runtime_error("theme '" + _name +
                             "': no color configured for '" + key + "'");
}

bool Theme::operator==(const Theme& other) const
{
    return _name == other._name && _colors == other._colors;
}

std::string Theme::svg(std::string_view assetPath) const
{
    const media_center::embedded::SvgAsset* asset =
        media_center::embedded::findSvg(assetPath);
    if (!asset)
    {
        throw std::runtime_error("embedded SVG not found: " +
                                 std::string(assetPath));
    }

    std::string source(asset->source);
    const std::string key = assetKey(assetPath);

    if (isBatteryAsset(key))
    {
        const bool hasOuter = replaceAll(
            source, BATTERY_OUTER, requiredColor(key + "_outer"));
        const bool hasInner = replaceAll(
            source, BATTERY_INNER, requiredColor(key + "_inner"));
        if (!hasOuter || !hasInner)
        {
            throw std::runtime_error("battery SVG has invalid color placeholders: " +
                                     std::string(assetPath));
        }
    }
    else if (source.find(SVG_PLACEHOLDER) != std::string::npos)
    {
        replaceAll(source, SVG_PLACEHOLDER, requiredColor(key));
    }

    return source;
}

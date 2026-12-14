#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

class Theme
{
    private:
        using Colors = std::unordered_map<std::string, std::string>;

        std::string _name;
        Colors      _colors;
        unsigned    _background = 0;

        std::string requiredColor(const std::string& key) const;

    public:
        explicit Theme(const std::filesystem::path& configPath);

        static std::filesystem::path configPath();

        const std::string& name() const noexcept;
        unsigned background() const noexcept;
        std::string svg(std::string_view assetPath) const;

        bool operator==(const Theme& other) const;
};

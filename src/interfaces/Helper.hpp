#pragma once

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace CompanionsPath
{
    struct Helper
    {
        static std::string Capitalize(std::string text)
        {
            if (!text.empty()) {
                text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
            }
            return text;
        }

        static std::string MakeIdLabel(std::string_view text, std::string_view id)
        {
            std::string result;
            result.reserve(text.size() + 3 + id.size());
            result.append(text);
            result.append("###");
            result.append(id);
            return result;
        }

        static std::string Join(const std::vector<std::string>& items, std::string_view separator = ", ")
        {
            std::string result;
            for (std::size_t i = 0; i < items.size(); ++i) {
                if (i > 0) {
                    result.append(separator);
                }
                result.append(items[i]);
            }
            return result;
        }

        static std::string FormatFloat(float value)
        {
            char buf[32];
            const float rounded = std::round(value * 100.0f) / 100.0f;
            if (std::fabs(rounded - std::round(rounded)) < 0.005f) {
                std::snprintf(buf, sizeof(buf), "%.0f", rounded);
            } else {
                const int len = std::snprintf(buf, sizeof(buf), "%.2f", rounded);
                if (len > 0 && static_cast<std::size_t>(len) < sizeof(buf) && buf[len - 1] == '0') {
                    buf[len - 1] = '\0';
                }
            }
            return std::string(buf);
        }
    };
}

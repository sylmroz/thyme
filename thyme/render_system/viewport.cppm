export module th.render_system.viewport;

import std.compat;

namespace th {

export struct Viewport {
    std::int32_t left;
    std::int32_t bottom;
    std::uint32_t width;
    std::uint32_t height;

    auto operator<=>(const Viewport&) const -> std::strong_ordering = default;
};

}

#pragma once

#include <Core/api/graphics/textures.h>
#include <Core/property.h>
#include <Modloader/app/structs/SpellUIItem.h>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>


namespace randomizer::features::wheel {
    core::Property<bool>& is_wheel_visible();

    // Numbers match the wheel item indices from the game
    enum class WheelItemPosition {
        Top = 0,
        TopRight = 1,
        RightTop = 2,
        Right = 3,
        RightBottom = 4,
        BottomRight = 5,
        Bottom = 6,
        BottomLeft = 7,
        LeftBottom = 8,
        Left = 9,
        LeftTop = 10,
        TopLeft = 11,
    };

    enum class WheelBind {
        Ability1,
        Ability2,
        Ability3,
    };

    NLOHMANN_JSON_SERIALIZE_ENUM(
        WheelItemPosition,
        {
            {WheelItemPosition::Top,         "Top"        },
            {WheelItemPosition::TopRight,    "TopRight"   },
            {WheelItemPosition::RightTop,    "RightTop"   },
            {WheelItemPosition::Right,       "Right"      },
            {WheelItemPosition::RightBottom, "RightBottom"},
            {WheelItemPosition::BottomRight, "BottomRight"},
            {WheelItemPosition::Bottom,      "Bottom"     },
            {WheelItemPosition::BottomLeft,  "BottomLeft" },
            {WheelItemPosition::LeftBottom,  "LeftBottom" },
            {WheelItemPosition::Left,        "Left"       },
            {WheelItemPosition::LeftTop,     "LeftTop"    },
            {WheelItemPosition::TopLeft,     "TopLeft"    },
    }
    );

    struct WheelItem {
        using on_pressed_fn_t = std::function<void(int wheel, WheelItemPosition item, WheelBind binding)>;
        using wheel_action_fn_t = void (*)(WheelItem const& entry, app::SpellUIItem* item, WheelBind binding);

        core::Property<std::string> name;
        core::Property<std::string> description;
        std::optional<core::api::graphics::textures::Texture::ptr_t> texture = std::nullopt;
        std::optional<core::api::graphics::textures::TextureIdentifier> texture_identifier = std::nullopt;
        app::Color color = {1.0f, 1.0f, 1.0f, 1.0f};
        std::optional<on_pressed_fn_t> on_ability_1_pressed = std::nullopt;
        std::optional<on_pressed_fn_t> on_ability_2_pressed = std::nullopt;
        std::optional<on_pressed_fn_t> on_ability_3_pressed = std::nullopt;
        bool visible = true;
        bool locked = false;  // True if the seed cannot change this item

        void set_texture(const std::optional<core::api::graphics::textures::TextureIdentifier>& texture_identifier);
        void set_color(int r, int g, int b, int a);
    };

    struct Wheel {
        std::unordered_map<WheelItemPosition, WheelItem> items;
        bool locked = false;  // True if the seed cannot change any item in this wheel
        bool pinned = false;  // True to not revert to the default wheel 0 (root) on wheel close as long as this wheel is open
    };

    const std::unordered_map<int, Wheel>& get_wheels();
    void add_or_modify_wheel_from_seed(int wheel, const std::function<void(Wheel& wheel)>& fn);
    void add_or_modify_wheel_item(int wheel, WheelItemPosition item, const std::function<void(WheelItem& item)>& fn);
    void add_or_modify_wheel_item_from_seed(int wheel, WheelItemPosition position, const std::function<void(WheelItem& item)>& fn);
    void remove_wheel_item(int wheel, WheelItemPosition item);
    void refresh_wheel_if_visible();
    bool set_active_wheel(int wheel);
    void set_wheel_sticky(int wheel, bool value);
    void set_wheel_behavior(int behavior);
    void reset_all_wheels();
    void initialize_internal_wheel_items();
    void force_hide_wheel();
} // namespace randomizer::features::wheel

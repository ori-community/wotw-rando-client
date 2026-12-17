#include <Common/ext.h>
#include <Core/api/game/game.h>
#include <Core/api/game/player.h>
#include <Core/api/graphics/textures.h>
#include <Core/api/messages/text_style.h>
#include <Core/api/system/message_provider.h>
#include <Modloader/app/methods/CleverMenuItem.h>
#include <Modloader/app/methods/CleverMenuItemSelectionManager.h>
#include <Modloader/app/methods/Core/Input.h>
#include <Modloader/app/methods/EquipmentRadialSelection.h>
#include <Modloader/app/methods/EquipmentWheel.h>
#include <Modloader/app/methods/EquipmentWheelUIDetails.h>
#include <Modloader/app/methods/Game/UI.h>
#include <Modloader/app/methods/MenuScreenManager.h>
#include <Modloader/app/methods/MessageBox.h>
#include <Modloader/app/methods/MoonMath_Line.h>
#include <Modloader/app/methods/MoonTimelineUiFader.h>
#include <Modloader/app/methods/RaceSystem.h>
#include <Modloader/app/methods/SeinController.h>
#include <Modloader/app/methods/SpellUIItem.h>
#include <Modloader/app/methods/UberShaderAPI.h>
#include <Modloader/app/methods/UnityEngine/GameObject.h>
#include <Modloader/app/methods/UnityEngine/Transform.h>
#include <Modloader/app/methods/UnityEngine/Vector3.h>
#include <Modloader/app/types/EquipmentWheel.h>
#include <Modloader/app/types/GameSettings.h>
#include <Modloader/app/types/Input_Cmd.h>
#include <Modloader/app/types/MessageBox.h>
#include <Modloader/app/types/Renderer.h>
#include <Modloader/app/types/TextBox.h>
#include <Modloader/app/types/UI.h>
#include <Modloader/il2cpp_helpers.h>
#include <Modloader/interception_macros.h>
#include <Modloader/modloader.h>
#include <Randomizer/features/wheel.h>
#include <Randomizer/input/rando_bindings.h>
#include <Randomizer/randomizer.h>
#include <array>
#include <unordered_map>
#include <unordered_set>


using namespace modloader;
using namespace app::classes;

enum class WheelBehavior { Standalone, Toggle };

WheelBehavior wheel_behavior = WheelBehavior::Standalone;

void refresh_wheel();

namespace randomizer::features::wheel {
    core::Property<bool>& is_wheel_visible() {
        static core::Property<bool> value{false};
        return value;
    }

    namespace {
        std::optional<il2cpp::WeakGCRef<app::EquipmentRadialSelection>> radial_selection_ref = std::nullopt;
        std::optional<il2cpp::WeakGCRef<app::CleverMenuItemSelectionManager>> wheel_selection_manager_ref = std::nullopt;

        bool custom_wheel_input = false;
        bool custom_wheel_on = false;
        bool is_about_to_show_a_menu_screen = false;
        bool is_force_hiding_wheel = false;
        int wheel_index = 0;
        std::unordered_map<int, Wheel> wheels;

        WheelItem* get_wheel_item(const WheelItemPosition index) {
            const auto wheel_it = wheels.find(wheel_index);
            if (wheel_it == wheels.end()) {
                return nullptr;
            }

            const auto item_id = wheel_it->second.items.find(index);
            if (item_id == wheel_it->second.items.end()) {
                return nullptr;
            }

            return &item_id->second;
        }

        WheelItem* get_wheel_item(const app::EquipmentType__Enum type) {
            const auto index = EquipmentRadialSelection::GetWheelIndex(type);
            return get_wheel_item(static_cast<WheelItemPosition>(index));
        }

        bool dont_fade = false;
        IL2CPP_INTERCEPT(void, MoonTimelineUiFader, FadeIn, app::MoonTimelineUiFader* this_ptr) {
            if (!dont_fade) {
                next::MoonTimelineUiFader::FadeIn(this_ptr);
            }
        }

        void update_wheel_position();

        IL2CPP_INTERCEPT(void, EquipmentWheel, Show, app::EquipmentWheel* this_ptr) {
            is_wheel_visible().set(true);
            next::EquipmentWheel::Show(this_ptr);
            update_wheel_position();
        }

        IL2CPP_INTERCEPT(void, EquipmentWheel, Hide, app::EquipmentWheel* this_ptr, bool change) {
            next::EquipmentWheel::Hide(this_ptr, change);
            is_wheel_visible().set(false);
        }

        IL2CPP_INTERCEPT(void, EquipmentWheel, HideImmediate, app::EquipmentWheel* this_ptr) {
            next::EquipmentWheel::HideImmediate(this_ptr);
            is_wheel_visible().set(false);
        }

        IL2CPP_INTERCEPT(
            void,
            MenuScreenManager,
            ShowMenuScreenInternal,
            app::MenuScreenManager* this_ptr,
            app::MenuScreenManager_Screens__Enum screen,
            bool play_open_sound,
            bool pause,
            bool skip_suspension
        ) {
            common::ScopedSetter _(is_about_to_show_a_menu_screen, true);
            next::MenuScreenManager::ShowMenuScreenInternal(this_ptr, screen, play_open_sound, pause, skip_suspension);
        }

        IL2CPP_INTERCEPT(void, MenuScreenManager, HideEquipmentWhell, app::MenuScreenManager* this_ptr) {
            if (wheel_behavior == WheelBehavior::Standalone && custom_wheel_input && !is_about_to_show_a_menu_screen && !is_force_hiding_wheel) {
                return;
            }

            return next::MenuScreenManager::HideEquipmentWhell(this_ptr);
        }

        void call_item_on_pressed_for_binding(
            const int wheel,
            const WheelItem& item,
            app::SpellUIItem* spell_ui_item,
            const WheelBind binding
        ) {
            const auto index = EquipmentRadialSelection::GetWheelIndex(spell_ui_item->fields.m_spell->fields.m_type);

            std::optional<WheelItem::on_pressed_fn_t> on_pressed = std::nullopt;
            switch (binding) {
                case WheelBind::Ability1:
                    on_pressed = item.on_ability_1_pressed;
                    break;
                case WheelBind::Ability2:
                    on_pressed = item.on_ability_2_pressed;
                    break;
                case WheelBind::Ability3:
                    on_pressed = item.on_ability_3_pressed;
                    break;
            }

            if (!on_pressed.has_value()) {
                return;
            }

            (*on_pressed)(wheel, static_cast<WheelItemPosition>(index), binding);

            // Refresh things.
            const auto equipment_wheel = types::EquipmentWheel::get_class()->static_fields->Instance;
            EquipmentWheelUIDetails::UpdateContext(equipment_wheel->fields.EquipmentDetailsCanvas, false);
            SpellUIItem::UpdateSpellIcon(spell_ui_item);
        }

        bool can_show_custom_wheel() {
            if (is_force_hiding_wheel || wheels.empty() || wheels[wheel_index].items.empty()) {
                return false;
            }

            if (!is_wheel_visible().get() &&
                (Game::UI::get_MainMenuVisible() || Game::UI::get_WorldMapVisible() || Game::UI::get_ShardShopVisible() || Game::UI::IsInventoryVisible())) {
                return false;
            }

            return RaceSystem::get_IsIdle();
        }

        bool can_show_vanilla_wheel() {
            const auto menu_screen_manager = types::UI::get_class()->static_fields->m_sMenu;

            if (menu_screen_manager->fields.m_isPaused || !MenuScreenManager::CanOpenMenus(menu_screen_manager, false)) {
                return false;
            }

            if (
                !core::api::game::player::ability(app::AbilityType__Enum::Sword).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::Bow).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::SpiritSpearSpell).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::Hammer).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::ChakramSpell).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::Grenade).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::MeditateSpell).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::FeatherFlap).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::Blaze).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::GlowSpell).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::TurretSpell).get() &&
                !core::api::game::player::ability(app::AbilityType__Enum::ChargeJump).get()
            ) {
                return false;
            }

            if (RaceSystem::get_ShouldLockEquipment(RaceSystem::get_Instance())) {
                return false;
            }

            if (core::api::game::game_controller()->fields.m_lockByAction) {
                return false;
            }

            if (SeinController::get_InputLocked(core::api::game::player::sein()->fields.Controller)) {
                return false;
            }

            return true;
        }

        void handle_custom_wheel(bool pressed) {
            if (pressed) {
                if (!can_show_custom_wheel()) {
                    return;
                }

                // auto wheel = types::EquipmentWheel::get_class()->static_fields->Instance;
                switch (wheel_behavior) {
                    case WheelBehavior::Standalone:
                        custom_wheel_input = true;
                        if (is_wheel_visible().get()) {
                            refresh_wheel_if_visible();
                        } else {
                            auto* menu_screen_manager = types::UI::get_class()->static_fields->m_sMenu;
                            MenuScreenManager::ShowEquipmentWheel(menu_screen_manager);
                        }

                        break;
                    case WheelBehavior::Toggle:
                        // TODO: implement toggle behavior
                        break;
                }
            } else {
                if (wheels.empty() || wheels[wheel_index].items.empty()) {
                    return;
                }

                // auto wheel = types::EquipmentWheel::get_class()->static_fields->Instance;
                switch (wheel_behavior) {
                    case WheelBehavior::Standalone: {
                        custom_wheel_input = false;
                        if (types::Input_Cmd::get_class()->static_fields->OpenWeaponWheel->fields.IsPressed && can_show_vanilla_wheel()) {
                            refresh_wheel_if_visible();
                        } else {
                            auto* menu_screen_manager = types::UI::get_class()->static_fields->m_sMenu;
                            MenuScreenManager::HideEquipmentWhell(menu_screen_manager);
                        }

                        if (!wheels[wheel_index].pinned) {
                            wheel_index = 0;
                        }

                        break;
                    }
                    case WheelBehavior::Toggle:
                        // TODO: implement toggle behavior
                        break;
                }
            }
        }

        [[maybe_unused]]
        auto on_randomizer_wheel_pressed = randomizer::input::event_bus().on<input::events::ActionPressed>(Action::OpenRandomizerWheel, [](auto) {
            handle_custom_wheel(true);
        });

        [[maybe_unused]]
        auto on_randomizer_wheel_released = randomizer::input::event_bus().on<input::events::ActionReleased>(Action::OpenRandomizerWheel, [](auto) {
            handle_custom_wheel(false);
        });

        bool override_set_active = false;
        bool override_set_active_value = false;
        IL2CPP_INTERCEPT(void, CleverMenuItem, RefreshVisible, app::CleverMenuItem* this_ptr) {
            if (custom_wheel_on && this_ptr->fields.m_selectionManager == il2cpp::deref_weak_gc_ref(wheel_selection_manager_ref)) {
                override_set_active = true;
                override_set_active_value = true;
            }

            next::CleverMenuItem::RefreshVisible(this_ptr);
            override_set_active = false;
        }

        IL2CPP_INTERCEPT(
            void,
            EquipmentRadialSelection,
            Populate,
            app::EquipmentRadialSelection* this_ptr,
            app::List_1_System_Object_* inventory_items,
            app::Object* grid_context
        ) {
            const auto wheel_selection_manager = this_ptr->fields.m_navigationManager;
            wheel_selection_manager->fields.KeepMouseInteractionsWhenInactive = false;
            wheel_selection_manager->fields.AlwaysHighlightCurrentMenuItem = false;
            wheel_selection_manager->fields.CheckIfActiveWhenSettingIndexToFirst = true;
            wheel_selection_manager_ref = il2cpp::WeakGCRef(wheel_selection_manager);

            custom_wheel_on = !wheels.empty() && custom_wheel_input;
            radial_selection_ref = il2cpp::WeakGCRef(this_ptr);

            next::EquipmentRadialSelection::Populate(this_ptr, inventory_items, grid_context);

            const auto wheel = types::EquipmentWheel::get_class()->static_fields->Instance;
            EquipmentWheelUIDetails::UpdateContext(wheel->fields.EquipmentDetailsCanvas, false);

            if (custom_wheel_on) {
                const int count = CleverMenuItemSelectionManager::get_MenuItemsCount(wheel_selection_manager);
                for (int i = 0; i < count; ++i) {
                    auto* menu_item = CleverMenuItemSelectionManager::GetMenuItem(wheel_selection_manager, i);
                    menu_item->fields.m_selectionManager = wheel_selection_manager;
                }
            }

            update_wheel_position();
        }

        IL2CPP_INTERCEPT(void, MenuScreenManager, OnEquipmentWheelKeyPress, app::MenuScreenManager* this_ptr) {
            if (!can_show_vanilla_wheel()) {
                return;
            }

            next::MenuScreenManager::OnEquipmentWheelKeyPress(this_ptr);
        }

        IL2CPP_INTERCEPT(void, UnityEngine::GameObject, SetActive, app::GameObject* this_ptr, bool value) {
            if (override_set_active) {
                value = override_set_active_value;
            }

            next::UnityEngine::GameObject::SetActive(this_ptr, value);
        }

        IL2CPP_INTERCEPT(bool, CleverMenuItem, get_IsVisible, app::CleverMenuItem* this_ptr) {
            if (custom_wheel_on && this_ptr->fields.m_selectionManager == il2cpp::deref_weak_gc_ref(wheel_selection_manager_ref)) {
                return true;
            }

            return next::CleverMenuItem::get_IsVisible(this_ptr);
        }

        IL2CPP_INTERCEPT(bool, CleverMenuItem, get_IsActivated, app::CleverMenuItem* this_ptr) {
            if (custom_wheel_on && this_ptr->fields.m_selectionManager == il2cpp::deref_weak_gc_ref(wheel_selection_manager_ref)) {
                return true;
            }

            return next::CleverMenuItem::get_IsActivated(this_ptr);
        }

        // Only used the first time you use the wheel.
        IL2CPP_INTERCEPT(bool, EquipmentWheel, HasElement, app::EquipmentType__Enum type) {
            if (custom_wheel_on) {
                const auto* entry = get_wheel_item(type);
                return entry != nullptr && entry->visible;
            }

            return next::EquipmentWheel::HasElement(type);
        }

        IL2CPP_INTERCEPT(app::CleverMenuItem*, CleverMenuItemSelectionManager, get_CleverMenuItemUnderCursor, app::CleverMenuItemSelectionManager* this_ptr) {
            const int count = CleverMenuItemSelectionManager::get_MenuItemsCount(this_ptr);
            const auto cursor = Core::Input::get_CursorPositionUI();
            app::CleverMenuItem* item = nullptr;
            float distance = INFINITY;

            for (int i = 0; i < count; ++i) {
                auto* current_item = CleverMenuItemSelectionManager::GetMenuItem(this_ptr, i);
                // This is the only meaningful change, we use get_IsActivated instead of calling the Activated delegate directly.
                if (!CleverMenuItem::get_IsVisible(current_item) || !CleverMenuItem::get_IsActivated(current_item)) {
                    continue;
                }

                const auto item_bounds = CleverMenuItem::get_Bounds(current_item);
                if ((item_bounds.m_XMin > cursor.x) || (cursor.x >= item_bounds.m_Width + item_bounds.m_XMin) || (item_bounds.m_YMin > cursor.y) ||
                    (cursor.y >= item_bounds.m_YMin + item_bounds.m_Height)) {
                    continue;
                }

                const app::Vector3 cursor_v3{cursor.x, cursor.y, 0.0f};
                const app::Vector3 center_v3{item_bounds.m_XMin + item_bounds.m_Width / 2.0f, item_bounds.m_YMin + item_bounds.m_Height / 2.0f, 0.0f};
                const float new_distance = UnityEngine::Vector3::Distance(center_v3, cursor_v3);
                if (new_distance < distance) {
                    item = current_item;
                    distance = new_distance;
                }
            }

            return item;
        }

        IL2CPP_INTERCEPT(void, EquipmentWheelUIDetails, UpdateContext, app::EquipmentWheelUIDetails* this_ptr, bool to_right) {
            if (custom_wheel_on) {
                auto* name_message_box = il2cpp::unity::get_component<app::MessageBox>(this_ptr->fields.NameGO, types::MessageBox::get_class());
                auto* description_message_box = il2cpp::unity::get_component<app::MessageBox>(this_ptr->fields.DescriptionGO, types::MessageBox::get_class());
                auto* description_text_box = il2cpp::unity::get_component<app::TextBox>(this_ptr->fields.DescriptionGO, types::TextBox::get_class());
                description_text_box->fields.maxHeight = 4.00000000;

                const WheelItem* entry = nullptr;
                if (this_ptr->fields.m_item != nullptr) {
                    entry = get_wheel_item(this_ptr->fields.m_item->fields.m_type);
                }

                if (entry != nullptr) {
                    const auto name = entry->name.get();
                    const auto description = entry->description.get();

                    text_style::create_styles(name_message_box->fields.TextBox, name);
                    name_message_box->fields.MessageProvider = core::api::system::create_message_provider(name);

                    text_style::create_styles(name_message_box->fields.TextBox, description);
                    description_message_box->fields.MessageProvider = core::api::system::create_message_provider(description);
                } else {
                    name_message_box->fields.MessageProvider = core::api::system::create_message_provider("Empty");
                    description_message_box->fields.MessageProvider = core::api::system::create_message_provider("");;
                }

                UnityEngine::GameObject::SetActive(this_ptr->fields.UsesEnergyGO, false);
                UnityEngine::GameObject::SetActive(this_ptr->fields.DrainsEnergyGO, false);
                MessageBox::RefreshText_1(name_message_box);
                MessageBox::RefreshText_1(description_message_box);
            } else {
                next::EquipmentWheelUIDetails::UpdateContext(this_ptr, to_right);
            }
        }

        IL2CPP_INTERCEPT(void, SpellUIItem, UpdateSpellIcon, app::SpellUIItem* this_ptr) {
            auto* renderer = il2cpp::unity::get_component<app::Renderer>(this_ptr->fields.IconGO, types::Renderer::get_class());
            if (custom_wheel_on) {
                WheelItem* entry = this_ptr->fields.m_spell != nullptr ? get_wheel_item(this_ptr->fields.m_spell->fields.m_type) : nullptr;
                if (entry == nullptr) {
                    next::SpellUIItem::UpdateSpellIcon(this_ptr);
                    return;
                }

                if (!entry->texture.has_value()) {
                    core::api::graphics::textures::get_empty_texture()->apply_to(renderer);
                    return;
                }

                (*entry->texture)->apply_to(renderer);
            } else {
                UberShaderAPI::SetColor_1(renderer, app::UberShaderProperty_Color__Enum::MainColor, app::Color(1, 1, 1, 1));
                next::SpellUIItem::UpdateSpellIcon(this_ptr);
            }
        }

        IL2CPP_INTERCEPT(void, SpellUIItem, UpdateSpellProperties, app::SpellUIItem* this_ptr, bool initialize) {
            // CustomWheelEntry* entry = this_ptr->fields.m_spell != nullptr ? get_wheel_entry(this_ptr->fields.m_spell->fields.m_type) : nullptr;
            if (custom_wheel_on) {
                UnityEngine::GameObject::SetActive(this_ptr->fields.EquippedGOB, false);
                UnityEngine::GameObject::SetActive(this_ptr->fields.EquippedGOX, false);
                UnityEngine::GameObject::SetActive(this_ptr->fields.EquippedGOY, false);
                UnityEngine::GameObject::SetActive(this_ptr->fields.EquippedShared, false);
                UnityEngine::GameObject::SetActive(this_ptr->fields.EnergyGO, false);
                UnityEngine::GameObject::SetActive(this_ptr->fields.NewGO, false);
            } else {
                next::SpellUIItem::UpdateSpellProperties(this_ptr, initialize);
            }
        }

        WheelBind native_binding_to_wheel_bind(app::SpellInventory_Binding__Enum native_binding) {
            switch (native_binding) {
                case app::SpellInventory_Binding__Enum::ButtonX:
                    return WheelBind::Ability1;
                case app::SpellInventory_Binding__Enum::ButtonY:
                    return WheelBind::Ability2;
                case app::SpellInventory_Binding__Enum::ButtonB:
                    return WheelBind::Ability3;
                default:
                    throw std::runtime_error(std::format("Couldn't map native binding {} to WheelBind", magic_enum::enum_name(native_binding)));
            }
        }

        IL2CPP_INTERCEPT(void, EquipmentWheel, OnPressButton, app::EquipmentWheel* this_ptr, app::SpellInventory_Binding__Enum binding) {
            if (custom_wheel_on) {
                auto* spell_ui_item = EquipmentWheel::get_SelectedSpellUIItem(this_ptr);
                if (spell_ui_item != nullptr && spell_ui_item->fields.m_spell != nullptr) {
                    const auto* item = get_wheel_item(spell_ui_item->fields.m_spell->fields.m_type);
                    if (item != nullptr) {
                        call_item_on_pressed_for_binding(wheel_index, *item, spell_ui_item, native_binding_to_wheel_bind(binding));
                    }
                }
            } else {
                next::EquipmentWheel::OnPressButton(this_ptr, binding);
            }
        }

        // Could technically add a 4th button here.
        // IL2CPP_INTERCEPT(, CleverMenuItem, void, OnPressed, (app::CleverMenuItem* this_ptr)) {
        //    CleverMenuItem::OnPressed(this_ptr);
        //    if (custom_wheel_on && this_ptr->fields.m_selectionManager == wheel_selection_manager)
        //    {
        //        auto wheel = types::EquipmentWheel::get_class()->static_fields->Instance;
        //        auto* item = EquipmentWheel::get_SelectedSpellUIItem(wheel);
        //        if (item != nullptr && item->fields.m_spell != nullptr)
        //        {
        //            auto* entry = get_wheel_entry(item->fields.m_spell->fields.m_type);
        //            if (entry != nullptr && entry->action != nullptr)
        //                entry->action(*entry, item, 3);
        //        }
        //    }
        //}

        void select_closest(app::CleverMenuItemSelectionManager* manager, const app::Vector2& axis) {
            const auto magnitude = sqrtf(axis.x * axis.x + axis.y * axis.y);
            if (magnitude < 0.2f) {
                return;
            }

            const auto manager_go = il2cpp::unity::get_game_object(manager);
            if (manager_go == nullptr) {
                return;
            }

            const auto line_p1 = UnityEngine::Transform::get_position(il2cpp::unity::get_transform(manager));
            const app::Vector3 line_p2{line_p1.x + axis.x / magnitude, line_p1.y + axis.y / magnitude, 0.0f};
            float distance = INFINITY;
            auto closest = -1;
            auto i = 0;

            for (; i < manager->fields.m_menuItems->fields._size; ++i) {
                const auto item = manager->fields.m_menuItems->fields._items->vector[i];
                const auto item_bounds = CleverMenuItem::get_Bounds(item);
                const app::Vector3 center_v3{item_bounds.m_XMin + item_bounds.m_Width / 2.0f, item_bounds.m_YMin + item_bounds.m_Height / 2.0f, 0.0f};
                const auto i_distance = MoonMath_Line::DistancePointToLine2D(line_p1, line_p2, center_v3);
                if (i_distance < distance) {
                    closest = i;
                    distance = i_distance;
                }
            }

            CleverMenuItemSelectionManager::set_IsHighlightVisible(manager, closest != -1);
            CleverMenuItemSelectionManager::SetCurrentItem(manager, closest, closest != -1);
            il2cpp::invoke(manager->fields.OnRadialItemChanged, "Invoke");
        }

        IL2CPP_INTERCEPT(void, CleverMenuItemSelectionManager, RefreshVisible, app::CleverMenuItemSelectionManager* this_ptr) {
            next::CleverMenuItemSelectionManager::RefreshVisible(this_ptr);
            // This is stupid but required because this function is called in a lambda.
            if (is_wheel_visible().get()) {
                update_wheel_position();
            }
        }

        void update_wheel_position() {
            const auto wheel = types::EquipmentWheel::get_class()->static_fields->Instance;
            auto* manager = wheel->fields.RadialSelection->fields.m_navigationManager;

            // Trigger movement so wheel updates selection after refresh.
            switch (types::GameSettings::get_class()->static_fields->Instance->fields.m_currentControlSchemes) {
                case app::ControlScheme__Enum::Switch:
                case app::ControlScheme__Enum::Controller:
                case app::ControlScheme__Enum::Keyboard:
                    select_closest(manager, manager->fields.m_lastMenuAxis);
                    break;
                case app::ControlScheme__Enum::KeyboardAndMouse:
                    const auto item = CleverMenuItemSelectionManager::get_CleverMenuItemUnderCursor(manager);
                    if (il2cpp::unity::is_valid(item)) {
                        CleverMenuItemSelectionManager::SetCurrentMenuItem(manager, item, true);
                        CleverMenuItem::OnHighlight(item, true);
                    }
                    break;
            }

            const auto current_item = CleverMenuItemSelectionManager::get_CurrentMenuItem(manager);
            if (current_item == nullptr) {
                CleverMenuItemSelectionManager::SetIndexToFirst(manager);
            }

            const auto radial_selection = il2cpp::deref_weak_gc_ref(radial_selection_ref);
            if (radial_selection.has_value()) {
                EquipmentRadialSelection::UpdateSelection(*radial_selection);
            }
        }
    } // namespace

    void WheelItem::set_texture(const std::optional<core::api::graphics::textures::TextureIdentifier>& new_texture_identifier) {
        if (texture_identifier == new_texture_identifier) {
            return;
        }

        texture_identifier = new_texture_identifier;
        if (!new_texture_identifier.has_value()) {
            texture = std::nullopt;
        } else {
            texture = new_texture_identifier->load(core::api::graphics::textures::UberShaderProperties().with_color(color));
        }
    }

    void WheelItem::set_color(const int r, const int g, const int b, const int a) {
        color = app::Color{r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f};
        if (texture.has_value()) {
            texture = texture.value()->with_uber_shader_properties(core::api::graphics::textures::UberShaderProperties().with_color(color));
        }
    }

    const std::unordered_map<int, Wheel>& get_wheels() {
        return wheels;
    }

    void add_or_modify_wheel_from_seed(int wheel, const std::function<void(Wheel& wheel)>& fn) {
        const auto wheel_it = wheels.find(wheel);
        if (wheel_it != wheels.end()) {
            if (wheel_it->second.locked) {
                warn("wheel", std::format("Tried to access locked wheel {}", wheel_it->first));
                return;
            }

            fn(wheel_it->second);
        } else {
            fn(wheels[wheel]);
        }
    }

    void add_or_modify_wheel_item(const int wheel, const WheelItemPosition item, const std::function<void(WheelItem& item)>& fn) {
        fn(wheels[wheel].items[item]);
        refresh_wheel_if_visible();
    }

    void add_or_modify_wheel_item_from_seed(int wheel_id, WheelItemPosition position, const std::function<void(WheelItem& item)>& fn) {
        add_or_modify_wheel_from_seed(wheel_id, [&](auto& wheel) {
            const auto item_it = wheel.items.find(position);
            if (item_it != wheel.items.end()) {
                if (item_it->second.locked) {
                    warn("wheel", std::format("Tried to access locked wheel item {} in wheel {}", magic_enum::enum_name(position), wheel_id));
                    return;
                }

                fn(item_it->second);
            } else {
                auto& item = wheel.items[position];

                // Callbacks on items created by the seed call the triggers defined by the seed
                item.on_ability_1_pressed = [=](auto, auto, auto) {
                    const auto command_id = game_seed().wheel_triggers().get_ability_1_command_id(wheel_id, position);
                    if (command_id.has_value()) {
                        game_seed().execute_command(*command_id);
                    }
                };
                item.on_ability_2_pressed = [=](auto, auto, auto) {
                    const auto command_id = game_seed().wheel_triggers().get_ability_2_command_id(wheel_id, position);
                    if (command_id.has_value()) {
                        game_seed().execute_command(*command_id);
                    }
                };
                item.on_ability_3_pressed = [=](auto, auto, auto) {
                    const auto command_id = game_seed().wheel_triggers().get_ability_3_command_id(wheel_id, position);
                    if (command_id.has_value()) {
                        game_seed().execute_command(*command_id);
                    }
                };

                fn(item);
            }

            refresh_wheel_if_visible();
        });
    }

    void remove_wheel_item(const int wheel, const WheelItemPosition item) {
        const auto wheel_it = wheels.find(wheel);
        if (wheel_it == wheels.end()) {
            warn("wheel", std::format("Tried to remove item from wheel {} but no such wheel exists", wheel));
            return;
        }

        const auto item_it = wheel_it->second.items.find(item);
        if (item_it == wheel_it->second.items.end()) {
            warn("wheel", std::format("Tried to remove item {} from wheel {} but no such wheel exists", magic_enum::enum_name(item), wheel));
            return;
        }

        wheel_it->second.items.erase(item_it);
    }

    void refresh_wheel_if_visible() {
        if (!is_wheel_visible().get()) {
            return;
        }

        dont_fade = true;
        const auto wheel_class = types::EquipmentWheel::get_class();
        if (!il2cpp::unity::is_valid(wheel_class)) {
            return;
        }

        const auto wheel = wheel_class->static_fields->Instance;
        if (!il2cpp::unity::is_valid(wheel)) {
            return;
        }

        EquipmentWheel::ShowImmediate(wheel);
        dont_fade = false;
    }

    bool set_active_wheel(const int wheel) {
        const auto it = wheels.find(wheel);
        if (it == wheels.end()) {
            warn("wheel", std::format("Wheel [{}] does not exist", wheel));
            return false;
        }

        wheel_index = wheel;
        refresh_wheel_if_visible();
        return true;
    }

    void set_wheel_sticky(const int wheel, const bool value) { wheels[wheel].pinned = value; }

    void set_wheel_behavior(const int behavior) { wheel_behavior = static_cast<WheelBehavior>(behavior); }

    // For cleanup.
    void reset_all_wheels() {
        custom_wheel_input = false;
        custom_wheel_on = false;
        wheel_index = 0;
        wheels.clear();
        initialize_internal_wheel_items();
    }

    void force_hide_wheel() {
        common::ScopedSetter _(is_force_hiding_wheel, true);

        custom_wheel_input = false;
        const auto menu_screen_manager = types::UI::get_class()->static_fields->m_sMenu;
        MenuScreenManager::HideEquipmentWhell(menu_screen_manager);
    }
} // namespace randomizer::features::wheel

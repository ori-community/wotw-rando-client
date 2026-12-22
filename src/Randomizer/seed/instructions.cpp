#include <Core/api/game/game.h>
#include <Core/constants.h>
#include <Core/core.h>
#include <Modloader/app/methods/Moon/VisualDebug/DebugRenderer.h>
#include <Randomizer/game/shops/shop.h>
#include <Randomizer/randomizer.h>
#include <Randomizer/seed/instructions.h>
#include <Randomizer/seed/instructions/arithmetic_float.h>
#include <Randomizer/seed/instructions/arithmetic_integer.h>
#include <Randomizer/seed/instructions/boolean_to_string.h>
#include <Randomizer/seed/instructions/compare_boolean.h>
#include <Randomizer/seed/instructions/compare_float.h>
#include <Randomizer/seed/instructions/compare_integer.h>
#include <Randomizer/seed/instructions/compare_string.h>
#include <Randomizer/seed/instructions/concatenate.h>
#include <Randomizer/seed/instructions/copy_boolean.h>
#include <Randomizer/seed/instructions/copy_float.h>
#include <Randomizer/seed/instructions/copy_integer.h>
#include <Randomizer/seed/instructions/copy_string.h>
#include <Randomizer/seed/instructions/deal_enemy_damage.h>
#include <Randomizer/seed/instructions/debug_log.h>
#include <Randomizer/seed/instructions/define_timer.h>
#include <Randomizer/seed/instructions/equip.h>
#include <Randomizer/seed/instructions/execute.h>
#include <Randomizer/seed/instructions/execute_if.h>
#include <Randomizer/seed/instructions/fetch_boolean.h>
#include <Randomizer/seed/instructions/fetch_float.h>
#include <Randomizer/seed/instructions/fetch_integer.h>
#include <Randomizer/seed/instructions/float_to_integer.h>
#include <Randomizer/seed/instructions/float_to_string.h>
#include <Randomizer/seed/instructions/integer_to_float.h>
#include <Randomizer/seed/instructions/integer_to_string.h>
#include <Randomizer/seed/instructions/is_in_circle.h>
#include <Randomizer/seed/instructions/is_in_rectangle.h>
#include <Randomizer/seed/instructions/is_in_shape.h>
#include <Randomizer/seed/instructions/logic_operation.h>
#include <Randomizer/seed/instructions/menu_close.h>
#include <Randomizer/seed/instructions/message_background.h>
#include <Randomizer/seed/instructions/message_destroy.h>
#include <Randomizer/seed/instructions/message_free.h>
#include <Randomizer/seed/instructions/message_free_alignment.h>
#include <Randomizer/seed/instructions/message_free_box_width.h>
#include <Randomizer/seed/instructions/message_free_coordinate_system.h>
#include <Randomizer/seed/instructions/message_free_hide.h>
#include <Randomizer/seed/instructions/message_free_horizontal_anchor.h>
#include <Randomizer/seed/instructions/message_free_position.h>
#include <Randomizer/seed/instructions/message_free_show.h>
#include <Randomizer/seed/instructions/message_free_vertical_anchor.h>
#include <Randomizer/seed/instructions/message_queued.h>
#include <Randomizer/seed/instructions/message_queued_scoped_pickup_position.h>
#include <Randomizer/seed/instructions/message_text.h>
#include <Randomizer/seed/instructions/message_timeout.h>
#include <Randomizer/seed/instructions/round.h>
#include <Randomizer/seed/instructions/save.h>
#include <Randomizer/seed/instructions/save_at.h>
#include <Randomizer/seed/instructions/server_sync_disable.h>
#include <Randomizer/seed/instructions/server_sync_enable.h>
#include <Randomizer/seed/instructions/set_boolean.h>
#include <Randomizer/seed/instructions/set_float.h>
#include <Randomizer/seed/instructions/set_integer.h>
#include <Randomizer/seed/instructions/set_string.h>
#include <Randomizer/seed/instructions/shape_circle.h>
#include <Randomizer/seed/instructions/shape_destroy.h>
#include <Randomizer/seed/instructions/shape_rectangle.h>
#include <Randomizer/seed/instructions/shop_item_description.h>
#include <Randomizer/seed/instructions/shop_item_hidden.h>
#include <Randomizer/seed/instructions/shop_item_icon.h>
#include <Randomizer/seed/instructions/shop_item_locked.h>
#include <Randomizer/seed/instructions/shop_item_name.h>
#include <Randomizer/seed/instructions/shop_item_price.h>
#include <Randomizer/seed/instructions/spoiler_map_icon.h>
#include <Randomizer/seed/instructions/spoiler_map_icon_mark_collected.h>
#include <Randomizer/seed/instructions/stack_copy_boolean.h>
#include <Randomizer/seed/instructions/stack_copy_float.h>
#include <Randomizer/seed/instructions/stack_copy_integer.h>
#include <Randomizer/seed/instructions/stack_copy_string.h>
#include <Randomizer/seed/instructions/stack_pop.h>
#include <Randomizer/seed/instructions/stack_push.h>
#include <Randomizer/seed/instructions/stack_push_boolean.h>
#include <Randomizer/seed/instructions/stack_push_float.h>
#include <Randomizer/seed/instructions/stack_push_integer.h>
#include <Randomizer/seed/instructions/stack_push_string.h>
#include <Randomizer/seed/instructions/stats_entry.h>
#include <Randomizer/seed/instructions/store_boolean.h>
#include <Randomizer/seed/instructions/store_float.h>
#include <Randomizer/seed/instructions/store_integer.h>
#include <Randomizer/seed/instructions/string_contains.h>
#include <Randomizer/seed/instructions/string_length.h>
#include <Randomizer/seed/instructions/trial_hint.h>
#include <Randomizer/seed/instructions/trigger_keybind.h>
#include <Randomizer/seed/instructions/unequip.h>
#include <Randomizer/seed/instructions/warp.h>
#include <Randomizer/seed/instructions/warp_icon.h>
#include <Randomizer/seed/instructions/warp_icon_destroy.h>
#include <Randomizer/seed/instructions/warp_icon_label.h>
#include <Randomizer/seed/instructions/weapon_wheel_close.h>
#include <Randomizer/seed/instructions/wheel_item_color.h>
#include <Randomizer/seed/instructions/wheel_item_description.h>
#include <Randomizer/seed/instructions/wheel_item_destroy.h>
#include <Randomizer/seed/instructions/wheel_item_icon.h>
#include <Randomizer/seed/instructions/wheel_item_name.h>
#include <Randomizer/seed/instructions/wheel_pinned.h>
#include <Randomizer/seed/instructions/wheel_reset_all.h>
#include <Randomizer/seed/instructions/wheel_switch.h>
#include <Randomizer/seed/instructions/world_name.h>
#include <Randomizer/seed/seed.h>
#include <Randomizer/uber_states/randomizer_uber_states.h>
#include <functional>
#include <utility>


using namespace app::classes;

namespace randomizer::seed {
    namespace {
        [[maybe_unused]]
        auto on_ready = modloader::event_bus().on<modloader::events::GameReady>([](auto) {
            game_seed().prevent_grants([]() { return game_seed().environment().should_prevent_grant(); });
        });

        bool did_reset_because_not_in_game = false;

        [[maybe_unused]]
        auto on_update = core::api::game::event_bus().on<core::api::game::events::Update>([](auto) {
            if (!core::api::game::in_game()) {
                if (!did_reset_because_not_in_game) {
                    game_seed().environment().reset_serialized_values();
                    did_reset_because_not_in_game = true;
                }
                return;
            }

            did_reset_because_not_in_game = false;
            game_seed().environment().process_free_message_boxes(core::api::game::delta_time());
            game_seed().environment().process_timers(core::api::game::delta_time());
            game_seed().environment().process_shapes();
        });

        using instruction_factories_t = std::unordered_map<std::string, std::function<std::unique_ptr<IInstruction>(const nlohmann::json& j)>>;

        template<class T>
        void register_instruction(instruction_factories_t& factories) {
            factories.emplace(T::INSTRUCTION_NAME, [](const nlohmann::json& j) {
                try {
                    return T::from_json(j);
                } catch (const InstructionError& e) {
                    modloader::error("instructions", std::format("Failed to parse instruction {}: {}", T::INSTRUCTION_NAME, e.what()));
                    throw;
                }
            });
        }

        instruction_factories_t instruction_factories = ([] -> instruction_factories_t {
            using namespace instructions;
            instruction_factories_t factories;

            register_instruction<ArithmeticFloat>(factories);
            register_instruction<ArithmeticInteger>(factories);
            register_instruction<BooleanToString>(factories);
            register_instruction<CompareBoolean>(factories);
            register_instruction<CompareFloat>(factories);
            register_instruction<CompareInteger>(factories);
            register_instruction<CompareString>(factories);
            register_instruction<Concatenate>(factories);
            register_instruction<CopyBoolean>(factories);
            register_instruction<CopyFloat>(factories);
            register_instruction<CopyInteger>(factories);
            register_instruction<CopyString>(factories);
            register_instruction<DealEnemyDamage>(factories);
            register_instruction<DebugLog>(factories);
            register_instruction<DefineTimer>(factories);
            register_instruction<Equip>(factories);
            register_instruction<Execute>(factories);
            register_instruction<ExecuteIf>(factories);
            register_instruction<FetchBoolean>(factories);
            register_instruction<FetchFloat>(factories);
            register_instruction<FetchInteger>(factories);
            register_instruction<FloatToInteger>(factories);
            register_instruction<FloatToString>(factories);
            register_instruction<IntegerToFloat>(factories);
            register_instruction<IntegerToString>(factories);
            register_instruction<IsInCircle>(factories);
            register_instruction<IsInRectangle>(factories);
            register_instruction<IsInShape>(factories);
            register_instruction<LogicOperation>(factories);
            register_instruction<MenuClose>(factories);
            register_instruction<MessageBackground>(factories);
            register_instruction<MessageDestroy>(factories);
            register_instruction<MessageFree>(factories);
            register_instruction<MessageFreeAlignment>(factories);
            register_instruction<MessageFreeBoxWidth>(factories);
            register_instruction<MessageFreeCoordinateSystem>(factories);
            register_instruction<MessageFreeHide>(factories);
            register_instruction<MessageFreeHorizontalAnchor>(factories);
            register_instruction<MessageFreePosition>(factories);
            register_instruction<MessageFreeShow>(factories);
            register_instruction<MessageFreeVerticalAnchor>(factories);
            register_instruction<MessageQueued>(factories);
            register_instruction<MessageQueuedScopedPickupPosition>(factories);
            register_instruction<MessageText>(factories);
            register_instruction<MessageTimeout>(factories);
            register_instruction<Round>(factories);
            register_instruction<Save>(factories);
            register_instruction<SaveAt>(factories);
            register_instruction<ServerSyncDisable>(factories);
            register_instruction<ServerSyncEnable>(factories);
            register_instruction<SetBoolean>(factories);
            register_instruction<SetFloat>(factories);
            register_instruction<SetInteger>(factories);
            register_instruction<SetString>(factories);
            register_instruction<ShapeCircle>(factories);
            register_instruction<ShapeDestroy>(factories);
            register_instruction<ShapeRectangle>(factories);
            register_instruction<ShopItemDescription>(factories);
            register_instruction<ShopItemHidden>(factories);
            register_instruction<ShopItemIcon>(factories);
            register_instruction<ShopItemLocked>(factories);
            register_instruction<ShopItemName>(factories);
            register_instruction<ShopItemPrice>(factories);
            register_instruction<SpoilerMapIcon>(factories);
            register_instruction<SpoilerMapIconMarkCollected>(factories);
            register_instruction<StackCopyBoolean>(factories);
            register_instruction<StackCopyFloat>(factories);
            register_instruction<StackCopyInteger>(factories);
            register_instruction<StackCopyString>(factories);
            register_instruction<StackPop>(factories);
            register_instruction<StackPush>(factories);
            register_instruction<StackPushBoolean>(factories);
            register_instruction<StackPushFloat>(factories);
            register_instruction<StackPushInteger>(factories);
            register_instruction<StackPushString>(factories);
            register_instruction<StatsEntry>(factories);
            register_instruction<StoreBoolean>(factories);
            register_instruction<StoreFloat>(factories);
            register_instruction<StoreInteger>(factories);
            register_instruction<StringContains>(factories);
            register_instruction<StringLength>(factories);
            register_instruction<TrialHint>(factories);
            register_instruction<TriggerKeybind>(factories);
            register_instruction<Unequip>(factories);
            register_instruction<Warp>(factories);
            register_instruction<WarpIcon>(factories);
            register_instruction<WarpIconDestroy>(factories);
            register_instruction<WarpIconLabel>(factories);
            register_instruction<WeaponWheelClose>(factories);
            register_instruction<WheelItemColor>(factories);
            register_instruction<WheelItemDescription>(factories);
            register_instruction<WheelItemDestroy>(factories);
            register_instruction<WheelItemIcon>(factories);
            register_instruction<WheelItemName>(factories);
            register_instruction<WheelPinned>(factories);
            register_instruction<WheelResetAll>(factories);
            register_instruction<WheelSwitch>(factories);
            register_instruction<WorldName>(factories);

            return factories;
        })();
    } // namespace

    SeedExecutionEnvironment::SeedExecutionEnvironment(Seed& seed) : m_seed(seed) {
        m_event_bus_handles.push_back(core::api::game::event_bus().on<core::api::game::events::RestoreCheckpointPrepareSeedExecutionEnvironment>([this](auto) {
            restore_serialized_data_to_runtime();
        }));

        m_event_bus_handles.push_back(core::api::game::event_bus().on<core::api::game::events::Update>([this](auto) {
            if (this->m_trial_hints_dirty) {
                this->m_trial_hints_dirty = false;
                this->m_event_bus.emit(events::TrialHintsChanged());
            }
        }));

        m_event_bus_handles.push_back(core::api::game::event_bus().on<core::api::game::events::RenderDebugVisuals>([this](auto) {
            render_debug_visuals();
        }));

        m_event_bus_handles.push_back(multiplayer_universe().uber_state_handler().event_bus().on<online::UberStateHandler::events::BeforeSyncUberState>([this](const auto& event) {
            event.prevent_sync = event.prevent_sync || m_sync_disabled_uber_ids.contains(event.uber_id);
        }));
    }

    nlohmann::json SeedExecutionEnvironment::json_serialize() {
        m_serialized_free_message_boxes.clear();
        for (const auto& [id, free_message_box]: m_free_message_boxes) {
            m_serialized_free_message_boxes[id] = {
                free_message_box.message_box->coordinate_system().get(),
                free_message_box.message_box->position().get(),
                free_message_box.message_box->text().get(),
                free_message_box.message_box->text_alignment().get(),
                free_message_box.message_box->box_width().get(),
                free_message_box.message_box->box_horizontal_anchor().get(),
                free_message_box.message_box->box_vertical_anchor().get(),
                free_message_box.message_box->show_background().get(),
                free_message_box.timeout,
                free_message_box.visible,
            };
        }

        m_serialized_warp_icons.clear();
        for (const auto& [id, icon]: m_warp_icons) {
            m_serialized_warp_icons[id] = {
                icon->label_text.get(),
                icon->world_position.get(),
            };
        }

        m_serialized_spoiler_map_icons.clear();
        for (const auto& [id, icon]: m_spoiler_map_icons) {
            m_serialized_spoiler_map_icons[id] = {
                icon->label_text.get(),
                icon->world_position.get(),
                icon->type.get(),
            };
        }

        m_serialized_wheel_items.clear();
        for (const auto& [wheel_id, wheel] : features::wheel::get_wheels()) {
            if (wheel.locked) {
                continue;
            }

            for (const auto& [position, wheel_item] : wheel.items) {
                if (wheel_item.locked) {
                    continue;
                }

                m_serialized_wheel_items.push_back({
                    .wheel = wheel_id,
                    .position = position,
                    .name = wheel_item.name.get(),
                    .description = wheel_item.description.get(),
                    .color = wheel_item.color,
                    .texture_identifier = wheel_item.texture_identifier
                });
            }
        }

        nlohmann::json j = *this;
        return j;
    }

    void SeedExecutionEnvironment::json_deserialize(nlohmann::json& j) {
        j.get_to(*this);
        m_trial_hints_dirty = true;
    }

    void SeedExecutionEnvironment::reset_serialized_values() {
        m_free_message_boxes.clear();
        m_queued_message_boxes.clear();
        m_prevent_grant = false;
        m_serialized_free_message_boxes.clear();
        m_serialized_warp_icons.clear();
        m_serialized_spoiler_map_icons.clear();
        m_shapes.clear();
        m_warp_icons.clear();
        m_trial_hints.clear();
        m_trial_hints_dirty = true;
    }

    void SeedExecutionEnvironment::reset_volatile_values() {
        m_spoiler_map_icons.clear();
        m_timers.clear();
    }

    void SeedExecutionEnvironment::process_free_message_boxes(float delta) {
        std::unordered_set<int> to_destroy;
        for (auto& [id, free_message_box]: m_free_message_boxes) {
            if (free_message_box.timeout.has_value()) {
                free_message_box.timeout.value() -= delta;
                if (free_message_box.timeout.value() < 0) {
                    to_destroy.emplace(id);
                }
            }
        }

        for (const auto id: to_destroy) {
            m_free_message_boxes.erase(id);
        }
    }

    void SeedExecutionEnvironment::process_timers(float delta) {
        const auto game_controller = core::api::game::game_controller();
        for (auto& timer: m_timers) {
            if (!game_controller->fields._IsSuspended_k__BackingField && timer.toggle.get<bool>()) {
                timer.value.set(timer.value.get<float>() + delta);
            }
        }
    }

    void SeedExecutionEnvironment::process_shapes() {
        std::vector<std::size_t> command_queue;
        for (auto& [shape_id, shape]: m_shapes) {
            const auto player_is_inside = shape.is_inside(modloader::math::to_vec2(core::api::game::player::get_position()));

            if (player_is_inside == shape.player_was_inside_at_last_check) {
                continue;
            }

            shape.player_was_inside_at_last_check = player_is_inside;

            const auto command_id = player_is_inside
                ? game_seed().shape_triggers().get_enter_command_id(shape_id)
                : game_seed().shape_triggers().get_leave_command_id(shape_id);

            if (command_id.has_value()) {
                command_queue.push_back(*command_id);
            }
        }

        for (const auto& command_id: command_queue) {
            m_seed.execute_command(command_id);
        }
    }

    void SeedExecutionEnvironment::clear_free_message_boxes() { m_free_message_boxes.clear(); }

    void SeedExecutionEnvironment::set_warp_icon(const std::size_t id, const map::icons::MapIcon::ptr_t& icon) { m_warp_icons[id] = icon; }

    void SeedExecutionEnvironment::modify_warp_icon(const std::size_t id, const std::function<void(map::icons::MapIcon::ptr_t&)>& fn) {
        if (!m_warp_icons.contains(id)) {
            return;
        }

        fn(m_warp_icons[id]);
    }

    auto SeedExecutionEnvironment::erase_warp_icon(std::size_t id) -> void {
        const auto icon = m_warp_icons.find(id);
        if (icon != m_warp_icons.end()) {
            m_warp_icons.erase(icon);
        }
    }

    void SeedExecutionEnvironment::add_timer(const SeedTimer& timer) {
        const auto timer_exists = std::ranges::any_of(m_timers.begin(), m_timers.end(), [&timer](const auto& t) {
            return t.value == timer.value;
        });

        if (timer_exists) {
            modloader::warn(
                "instructions",
                std::format(
                    "DefineTimer: Cannot define timer on {} because a timer already exists with that target.",
                    timer.value.get_uber_id()
                )
            );
            return;
        }

        m_timers.push_back(timer);
    }

    void SeedExecutionEnvironment::execute_without_grants(const std::function<void()>& fn) {
        common::ScopedSetter _(m_prevent_grant, true);
        fn();
    }

    void SeedExecutionEnvironment::add_free_message_box(std::size_t id, const std::shared_ptr<core::api::messages::MessageBox>& message_box) {
        m_free_message_boxes[id].message_box = message_box;
        m_queued_message_boxes.erase(id);
    }

    void SeedExecutionEnvironment::add_queued_message_box(std::size_t id, const randomizer::messages::QueuedMessage::weak_ptr_t& queued_message) {
        m_queued_message_boxes[id] = queued_message;
        m_free_message_boxes.erase(id);
    }

    void SeedExecutionEnvironment::modify_free_message_box(std::size_t id, const std::function<void(FreeMessageBox&)>& fn) {
        if (!m_free_message_boxes.contains(id)) {
            return;
        }

        fn(m_free_message_boxes[id]);
    }

    void SeedExecutionEnvironment::modify_queued_message_box(std::size_t id, const std::function<void(randomizer::messages::QueuedMessage&)>& fn) {
        const auto it = m_queued_message_boxes.find(id);
        if (it == m_queued_message_boxes.end()) {
            return;
        }

        const auto queued_message = it->second;
        if (!queued_message.expired()) {
            fn(*queued_message.lock());
        }
    }

    void SeedExecutionEnvironment::remove_free_message_box(const std::size_t id) {
        m_free_message_boxes.erase(id);
    }

    void SeedExecutionEnvironment::set_queued_message_box_timeout(const std::size_t id, float timeout) const {
        const auto it = m_queued_message_boxes.find(id);
        if (it == m_queued_message_boxes.end()) {
            return;
        }

        const auto queued_message = it->second;
        if (!queued_message.expired()) {
            queued_message.lock()->properties().time_left = timeout;
        }
    }

    void SeedExecutionEnvironment::set_free_message_box_timeout(std::size_t id, float timeout) {
        if (m_free_message_boxes.contains(id)) {
            m_free_message_boxes.at(id).timeout = timeout;
        }
    }

    std::optional<map::icons::MapIcon::ptr_t> SeedExecutionEnvironment::get_spoiler_map_icon(std::size_t id) const {
        const auto it = m_spoiler_map_icons.find(id);
        if (it == m_spoiler_map_icons.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    void SeedExecutionEnvironment::set_spoiler_map_icon(const std::size_t id, const map::icons::MapIcon::ptr_t& map_icon) {
        m_spoiler_map_icons[id] = map_icon;
    }

    void SeedExecutionEnvironment::set_shape(const std::size_t id, const SeedShape& shape) {
        m_shapes.insert_or_assign(id, shape);
    }

    void SeedExecutionEnvironment::modify_shape(const std::size_t id, const std::function<void(SeedShape&)>& fn) {
        const auto it = m_shapes.find(id);
        if (it == m_shapes.end()) {
            return;
        }

        fn(it->second);
    }

    std::optional<std::reference_wrapper<SeedShape>> SeedExecutionEnvironment::get_shape(const std::size_t id) {
        const auto it = m_shapes.find(id);
        if (it == m_shapes.end()) {
            return std::nullopt;
        }

        return it->second;
    }

    void SeedExecutionEnvironment::destroy_shape(std::size_t id) {
        m_shapes.erase(id);
    }

    common::Droppable::ptr_t SeedExecutionEnvironment::scope_queued_message_pickup_position() {
        const auto previous_value = this->m_queued_message_pickup_position_in_current_scope;
        return common::Droppable::create([this, previous_value] {
            this->m_queued_message_pickup_position_in_current_scope = previous_value;
        });
    }

    void SeedExecutionEnvironment::set_queued_message_pickup_position_in_current_scope(app::Vector2 position) {
        this->m_queued_message_pickup_position_in_current_scope = position;
    }

    void SeedExecutionEnvironment::set_trial_hint(trials::SpiritTrialLocation location, const std::string& hint) {
        this->m_trial_hints.insert({location, hint});
        this->m_trial_hints_dirty = true;
    }

    void SeedExecutionEnvironment::set_sync_disabled(const core::api::uber_states::UntypedUberId& id) {
        m_sync_disabled_uber_ids.insert(id);
    }

    void SeedExecutionEnvironment::set_sync_allowed(const core::api::uber_states::UntypedUberId& id) {
        m_sync_disabled_uber_ids.erase(id);
    }

    void SeedExecutionEnvironment::restore_serialized_data_to_runtime() {
        m_free_message_boxes.clear();
        for (const auto& [id, serialized_box]: m_serialized_free_message_boxes) {
            const auto free_message_box = std::make_shared<core::api::messages::MessageBox>();
            free_message_box->coordinate_system().set(serialized_box.coordinate_system);
            free_message_box->position().set(serialized_box.position);
            free_message_box->text().set(serialized_box.text);
            free_message_box->text_alignment().set(serialized_box.text_alignment);
            free_message_box->box_width().set(serialized_box.box_width);
            free_message_box->box_horizontal_anchor().set(serialized_box.horizontal_anchor);
            free_message_box->box_vertical_anchor().set(serialized_box.vertical_anchor);
            free_message_box->show_background().set(serialized_box.show_background);

            if (serialized_box.visible) {
                free_message_box->show(true, false);
            }

            m_free_message_boxes[id] = {
                .message_box = free_message_box,
                .timeout = serialized_box.timeout,
                .visible = serialized_box.visible,
            };
        }

        m_warp_icons.clear();
        for (const auto& [id, serialized_icon] : m_serialized_warp_icons) {
            const auto warp_icon = instructions::WarpIcon::create_warp_icon(serialized_icon.position, serialized_icon.label);
            m_warp_icons[id] = warp_icon;
        }

        m_spoiler_map_icons.clear();
        for (const auto& [id, serialized_icon] : m_serialized_spoiler_map_icons) {
            const auto spoiler_map_icon = instructions::SpoilerMapIcon::create_spoiler_map_icon(serialized_icon.position, serialized_icon.type, serialized_icon.label);
            m_spoiler_map_icons[id] = spoiler_map_icon;
        }

        features::wheel::reset_all_wheels();
        for (const auto& serialized_item : m_serialized_wheel_items) {
            const auto wheel = serialized_item.wheel;
            const auto position = serialized_item.position;

            features::wheel::add_or_modify_wheel_item_from_seed(wheel, position, [&](auto& item) {
                item.name.set(serialized_item.name);
                item.description.set(serialized_item.description);
                item.color = serialized_item.color;
                item.set_texture(serialized_item.texture_identifier);
            });
        }
    }

    void SeedExecutionEnvironment::render_debug_visuals() {
        static auto& draw_shapes_in_debug_renderer_state = uber_states::state<"debugRenderer", "shapes">();

        if (!draw_shapes_in_debug_renderer_state.get()) {
            return;
        }

        constexpr app::Color POSITION_TRIGGER_COLOR(1, 1, 0, 1);

        for (auto& shape: m_shapes | std::views::values) {
            shape.form | vx::match {
                [&](const SeedShape::RectangleForm& s) {
                    Moon::VisualDebug::DebugRenderer::RenderLine(
                        modloader::math::to_vec3({s.x_min, s.y_min}),
                        modloader::math::to_vec3({s.x_max, s.y_min}),
                        POSITION_TRIGGER_COLOR,
                        true
                    );
                    Moon::VisualDebug::DebugRenderer::RenderLine(
                        modloader::math::to_vec3({s.x_max, s.y_min}),
                        modloader::math::to_vec3({s.x_max, s.y_max}),
                        POSITION_TRIGGER_COLOR,
                        true
                    );
                    Moon::VisualDebug::DebugRenderer::RenderLine(
                        modloader::math::to_vec3({s.x_max, s.y_max}),
                        modloader::math::to_vec3({s.x_min, s.y_max}),
                        POSITION_TRIGGER_COLOR,
                        true
                    );
                    Moon::VisualDebug::DebugRenderer::RenderLine(
                        modloader::math::to_vec3({s.x_min, s.y_max}),
                        modloader::math::to_vec3({s.x_min, s.y_min}),
                        POSITION_TRIGGER_COLOR,
                        true
                    );
                },
                [&](const SeedShape::CircleForm& s) {
                    double radius = std::sqrt(s.radius_squared);
                    app::Vector2 first;
                    app::Vector2 previous;
                    for (double a = 0.0; a < core::TAU; a += core::TAU / 100.0) {
                        if (a == 0.0) {
                            first.x = s.center_x + std::cos(a) * radius;
                            first.y = s.center_y + std::sin(a) * radius;
                            previous = first;
                            continue;
                        }

                        app::Vector2 current(
                            s.center_x + std::cos(a) * radius,
                            s.center_y + std::sin(a) * radius
                        );
                        Moon::VisualDebug::DebugRenderer::RenderLine(
                            modloader::math::to_vec3(previous),
                            modloader::math::to_vec3(current),
                            POSITION_TRIGGER_COLOR,
                            true
                        );

                        previous = current;
                    }

                    Moon::VisualDebug::DebugRenderer::RenderLine(
                       modloader::math::to_vec3(previous),
                       modloader::math::to_vec3(first),
                       POSITION_TRIGGER_COLOR,
                       true
                   );
                }
            };
        }
    }

    std::unique_ptr<IInstruction> create_instruction(const nlohmann::json& j) {
        if (j.is_string()) {
            const auto it = instruction_factories.find(j.get<std::string>());
            if (it == instruction_factories.end()) {
                throw RandoException("Unknown command");
            }

            return std::move(it->second(j));
        } else {
            const auto it = instruction_factories.find(j.begin().key());
            if (it == instruction_factories.end()) {
                throw RandoException("Unknown command");
            }

            return std::move(it->second(j.begin().value()));
        }
    }

    void to_json(nlohmann::json& j, const SeedTimer& timer) {
        j = nlohmann::json{
                {"toggle",
                 {
                     {"group", timer.toggle.get_uber_id().group},
                     {"member", timer.toggle.get_uber_id().member},
                 }},
                {"value",
                 {
                     {"group", timer.value.get_uber_id().group},
                     {"member", timer.value.get_uber_id().member},
                 }}
        };
    }

    void from_json(const nlohmann::json& j, SeedTimer& timer) {
        const auto j_toggle = j.at("toggle");
        const auto j_value = j.at("value");
        timer.toggle = core::api::uber_states::UntypedUberState(j_toggle.at("group").get<int>(), j_toggle.at("member").get<int>());
        timer.value = core::api::uber_states::UntypedUberState(j_value.at("group").get<int>(), j_value.at("member").get<int>());
    }

    bool SeedShape::RectangleForm::is_inside(const app::Vector2& point) const {
        return x_min <= point.x && point.x <= x_max && y_min <= point.y && point.y <= y_max;
    }

    bool SeedShape::CircleForm::is_inside(const app::Vector2& point) const {
        return modloader::math::distance2(point, {center_x, center_y}) <= radius_squared;
    }

    bool SeedShape::is_inside(const app::Vector2& point) const {
        return form | vx::match {
            [&](const RectangleForm& s) {
                return s.is_inside(point);
            },
            [&](const CircleForm& s) {
                return s.is_inside(point);
            }
        };
    }
} // namespace randomizer::seed

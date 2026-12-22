#pragma once

#include <Common/variant_index.h>
#include <Core/save_meta/save_meta.h>
#include <Core/utils/json_serializers.h>
#include <Randomizer/features/trial_texts.h>
#include <Randomizer/features/wheel.h>
#include <Randomizer/map/map_icons.h>
#include <Randomizer/messages/message_queue.h>
#include <Randomizer/seed/memory.h>
#include <memory>
#include <nlohmann/adl_serializer.hpp>
#include <stack>
#include <string>
#include <vector>


namespace randomizer::seed {
    class Seed;
    struct SeedExecutionEnvironment;

    class InstructionError final : public std::runtime_error {
    public:
        explicit InstructionError(const std::string& m_message) :
            runtime_error(m_message) {}
    };

    struct IInstruction {
        virtual ~IInstruction() = default;
        virtual void execute(Seed& seed, memory::SeedMemory& memory, SeedExecutionEnvironment& environment) = 0;
        virtual std::string to_string(const Seed& seed, const memory::SeedMemory& memory) = 0;
        virtual std::string_view get_name() const = 0;
    };

    struct SeedTimer {
        core::api::uber_states::UntypedUberState toggle;
        core::api::uber_states::UntypedUberState value;
    };
    void to_json(nlohmann::json& j, const SeedTimer& timer);
    void from_json(const nlohmann::json& j, SeedTimer& timer);

    struct SeedShape {
        struct Form {
            virtual ~Form() = default;
            [[nodiscard]] virtual bool is_inside(const app::Vector2& point) const = 0;
        };

        struct RectangleForm : Form {
            float x_min;
            float y_min;
            float x_max;
            float y_max;

            RectangleForm() :
                x_min(0),
                y_min(0),
                x_max(0),
                y_max(0) {}
            RectangleForm(float x_min, float y_min, float x_max, float y_max) :
                x_min(x_min),
                y_min(y_min),
                x_max(x_max),
                y_max(y_max) {}

            [[nodiscard]] bool is_inside(const app::Vector2& point) const override;

            NLOHMANN_DEFINE_TYPE_INTRUSIVE(
                RectangleForm,
                x_min,
                y_min,
                x_max,
                y_max
            );
        };

        struct CircleForm : Form {
            float center_x;
            float center_y;
            float radius_squared;

            CircleForm() :
                center_x(0),
                center_y(0),
                radius_squared(0) {}
            CircleForm(const float center_x, const float center_y, const float radius) :
                center_x(center_x),
                center_y(center_y),
                radius_squared(radius * radius) {}

            [[nodiscard]] bool is_inside(const app::Vector2& point) const override;

            NLOHMANN_DEFINE_TYPE_INTRUSIVE(
                CircleForm,
                center_x,
                center_y,
                radius_squared
            );
        };

        using form_t = std::variant<RectangleForm, CircleForm>;

        form_t form;
        bool player_was_inside_at_last_check = false;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(
            SeedShape,
            form,
            player_was_inside_at_last_check
        );

        [[nodiscard]] bool is_inside(const app::Vector2& point) const;
    };

    struct FreeMessageBox {
        std::shared_ptr<core::api::messages::MessageBox> message_box = nullptr;
        std::optional<float> timeout = std::nullopt;

        /**
         * Kept separate from the message box because the message box has animations, and we
         * just want to store a binary state.
         */
        bool visible = false;
    };

    struct SerializedFreeMessageBox {
        core::api::messages::CoordinateSystem coordinate_system;
        app::Vector3 position;
        std::string text;
        app::AlignmentMode__Enum text_alignment;
        float box_width;
        app::HorizontalAnchorMode__Enum horizontal_anchor;
        app::VerticalAnchorMode__Enum vertical_anchor;
        bool show_background;
        std::optional<float> timeout;
        bool visible;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(
            SerializedFreeMessageBox,
            coordinate_system,
            position,
            text,
            text_alignment,
            box_width,
            horizontal_anchor,
            vertical_anchor,
            show_background,
            timeout,
            visible
        );
    };

    struct SerializedWarpIcon {
        std::string label;
        app::Vector2 position;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(
            SerializedWarpIcon,
            label,
            position
        );
    };

    struct SerializedSpoilerMapIcon {
        std::string label;
        app::Vector2 position;
        map::icons::MapIcon::Type type;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(
            SerializedSpoilerMapIcon,
            label,
            position,
            type
        );
    };

    struct SerializedWheelItem {
        int wheel;
        features::wheel::WheelItemPosition position;
        std::string name;
        std::string description;
        app::Color color;
        std::optional<core::api::graphics::textures::TextureIdentifier> texture_identifier;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(
            SerializedWheelItem,
            wheel,
            position,
            name,
            description,
            color,
            texture_identifier
        );
    };

    struct SeedExecutionEnvironment final : public core::save_meta::CborSaveMetaSerializable {
        struct events {
            struct TrialHintsChanged {};

            using bus_t = common::EventBus<TrialHintsChanged>;
        };

        struct ItemSpoilerData {
            map::icons::MapIcon::Type icon_type;
            std::string label;
        };

        [[nodiscard]] bool should_prevent_grant() const { return m_prevent_grant; }
        [[nodiscard]] const auto& get_queued_message_boxes() const { return m_queued_message_boxes; }
        [[nodiscard]] const auto& get_free_message_boxes() const { return m_free_message_boxes; }
        [[nodiscard]] const auto& get_timers() const { return m_timers; }
        [[nodiscard]] const auto& get_spoiler_map_icons() const { return m_spoiler_map_icons; }
        [[nodiscard]] const auto& get_queued_message_pickup_position_in_current_scope() const { return m_queued_message_pickup_position_in_current_scope; }
        [[nodiscard]] const auto& get_trial_hints() const { return m_trial_hints; }
        [[nodiscard]] auto& event_bus() { return m_event_bus; }

        explicit SeedExecutionEnvironment(Seed& seed);
        SeedExecutionEnvironment(const SeedExecutionEnvironment& other) = delete;
        SeedExecutionEnvironment(SeedExecutionEnvironment&& other) = delete;

        nlohmann::json json_serialize() override;
        void json_deserialize(nlohmann::json& j) override;

        /**
         * Reset everything that is serialized, including their respective runtime instances
         */
        void reset_serialized_values();

        /**
         * Reset everything that is not serialized
         */
        void reset_volatile_values();

        /**
         * Advance free message boxes by the given delta time
         */
        void process_free_message_boxes(float delta);

        /**
         * Advance timers by the given delta time
         */
        void process_timers(float delta);

        /**
         * Processes box triggers. Should be called after changing Ori's
         * position (e.g. teleporting), at least once per frame.
         */
        void process_shapes();

        /**
         * Clear free message boxes. This should only be used for testing/debug purposes and
         * not in the normal game lifecycle.
         */
        void clear_free_message_boxes();

        /**
         * Add or override a warp icon ("custom TP")
         */
        void set_warp_icon(std::size_t id, const map::icons::MapIcon::ptr_t& icon);

        /**
         * Calls a lambda with a reference to a warp icon to be able to make modifications to it (e.g. change label).
         * Does nothing if a warp icon with the given ID does not exist.
         */
        void modify_warp_icon(std::size_t id, const std::function<void(map::icons::MapIcon::ptr_t&)>& fn);

        /**
         * Erase a warp icon. Does nothing when the given ID does not exist.
         */
        void erase_warp_icon(std::size_t id);

        /**
         * Add a timer
         */
        void add_timer(const SeedTimer& timer);

        /**
         * Execute a lambda immediate and prevent grants during its execution
         */
        void execute_without_grants(const std::function<void()>& fn);

        /**
         * Add a free message box. If a queued message box with the same ID exists, it will be destroyed.
         */
        void add_free_message_box(std::size_t id, const std::shared_ptr<core::api::messages::MessageBox>& message_box);

        /**
         * Add a queued message box. If a free message box with the same ID exists, it will be destroyed.
         */
        void add_queued_message_box(std::size_t id, const randomizer::messages::QueuedMessage::weak_ptr_t& queued_message);

        /**
         * Calls a lambda with a reference to a free message box to be able to make modifications to it (e.g. change text).
         * Does nothing if a free message box with the given ID does not exist.
         */
        void modify_free_message_box(std::size_t id, const std::function<void(FreeMessageBox&)>& fn);

        /**
         * Calls a lambda with a reference to a queued message box to be able to make modifications to it (e.g. change text).
         * Does nothing if a queued message box with the given ID does not exist.
         */
        void modify_queued_message_box(std::size_t id, const std::function<void(randomizer::messages::QueuedMessage&)>& fn);

        /**
         * Erase a free message box.
         * Does nothing if a free message box with the given ID does not exist.
         */
        void remove_free_message_box(std::size_t id);

        /**
         * Set the timeout of a queued message box to a specified value.
         * Does nothing if no queued message box with the given ID exists.
         */
        void set_queued_message_box_timeout(std::size_t id, float timeout) const;

        /**
         * Ses the timeout of a free message box to a specified value.
         * Does nothing if no free message box with the given ID exists.
         */
        void set_free_message_box_timeout(std::size_t id, float timeout);

        /**
         * Returns the spoiler map icon for a given ID, or nullopt if no spoiler map icon with that ID exists
         */
        [[nodiscard]]
        std::optional<map::icons::MapIcon::ptr_t> get_spoiler_map_icon(std::size_t id) const;

        /**
         * Set a spoiler map icon
         */
        void set_spoiler_map_icon(std::size_t location_id, const map::icons::MapIcon::ptr_t& map_icon);

        /**
         * Adds or sets a position trigger
         */
        void set_shape(std::size_t id, const SeedShape& shape);

        /**
         * Calls a lambda with a reference to a position trigger to be able to make modifications to it (e.g. changing the shape).
         * Does nothing if a position trigger with the given ID does not exist.
         */
        void modify_shape(std::size_t id, const std::function<void(SeedShape&)>& fn);

        /**
         * Returns a reference to a position trigger with the given ID, or nullopt if no trigger with
         * that ID exists.
         */
        std::optional<std::reference_wrapper<SeedShape>> get_shape(std::size_t id);

        /**
         * Destroys a position trigger.
         */
        void destroy_shape(std::size_t id);

        /**
         * When the returned droppable is dropped, it sets the queued message pickup
         * position back to the value it had when this function was called.
         */
        [[nodiscard]]
        common::Droppable::ptr_t scope_queued_message_pickup_position();

        /**
         * Sets the queued message pickup position. This is scoped to the current
         * seed command, see scope_queued_message_pickup_position.
         */
        void set_queued_message_pickup_position_in_current_scope(app::Vector2 position);

        /**
         * Sets the Spirit Trial hint for a given spirit trial.
         * The Spirit Trial hint is the message that appears when going to the end
         * of an activated Spirit Trial.
         */
        void set_trial_hint(trials::SpiritTrialLocation location, const std::string& hint);

        /**
         * Marks a Uber ID to never sync with the server
         */
        void set_sync_disabled(const core::api::uber_states::UntypedUberId& id);

        /**
         * Marks a Uber ID to be allowed to sync with the server.
         * The current server implementation must explicitly allow syncing the uber
         * ID though, so it's currently not possible to force-sync a uber state using
         * this.
         */
        void set_sync_allowed(const core::api::uber_states::UntypedUberId& id);

    private:
        // Serialized properties.
        // These are only serialized on-demand in json_serialize():
        std::unordered_map<std::size_t, SerializedFreeMessageBox> m_serialized_free_message_boxes;
        std::unordered_map<std::size_t, SerializedWarpIcon> m_serialized_warp_icons;
        std::unordered_map<std::size_t, SerializedSpoilerMapIcon> m_serialized_spoiler_map_icons;
        std::unordered_map<std::size_t, SeedShape> m_shapes;
        std::unordered_map<trials::SpiritTrialLocation, std::string> m_trial_hints;
        std::vector<SerializedWheelItem> m_serialized_wheel_items;
        std::unordered_set<core::api::uber_states::UntypedUberId> m_sync_disabled_uber_ids;

        NLOHMANN_DEFINE_TYPE_INTRUSIVE(
            SeedExecutionEnvironment,
            m_serialized_free_message_boxes,
            m_serialized_warp_icons,
            m_serialized_spoiler_map_icons,
            m_shapes,
            m_trial_hints,
            m_serialized_wheel_items,
            m_sync_disabled_uber_ids
        );

        // Runtime
        std::unordered_map<std::size_t, map::icons::MapIcon::ptr_t> m_warp_icons;
        std::unordered_map<std::size_t, FreeMessageBox> m_free_message_boxes;
        std::unordered_map<std::size_t, messages::QueuedMessage::weak_ptr_t> m_queued_message_boxes;
        bool m_prevent_grant = false;
        std::unordered_map<std::size_t, map::icons::MapIcon::ptr_t> m_spoiler_map_icons;
        std::vector<common::Droppable::ptr_t> m_event_bus_handles;
        Seed& m_seed;
        std::vector<SeedTimer> m_timers;
        std::optional<app::Vector2> m_queued_message_pickup_position_in_current_scope = std::nullopt;
        events::bus_t m_event_bus;
        bool m_trial_hints_dirty = false;

        /**
         * Restore serialized data (free message boxes, warp icons etc.) to runtime data.
         * By default, runtime entities is not deserialized immediately because deserialization
         * happens in multiple places in the game where you don't want to immediately create
         * runtime entities. E.g. when dying or in the main menu you don't want free message boxes
         * to appear. Instead, the runtime entities are only create on Respawn and FinishedLoadingSave
         * events.
         */
        void restore_serialized_data_to_runtime();

        void render_debug_visuals();
    };

    std::unique_ptr<IInstruction> create_instruction(const nlohmann::json& j);
}

NLOHMANN_JSON_NAMESPACE_BEGIN
template<>
struct adl_serializer<randomizer::seed::SeedShape::form_t> {
    static void to_json(nlohmann::json& j, const randomizer::seed::SeedShape::form_t& v) {
        v | vx::match {
            [&](const randomizer::seed::SeedShape::RectangleForm& shape) {
                j = shape;
            },
            [&](const randomizer::seed::SeedShape::CircleForm& shape) {
                j = shape;
            },
        };

        j["type"] = v.index();
    }

    static void from_json(const nlohmann::json& j, randomizer::seed::SeedShape::form_t& v) {
        switch (j.at("type").get<size_t>()) {
            case variant_index<randomizer::seed::SeedShape::form_t, randomizer::seed::SeedShape::RectangleForm>():
                v = j.get<randomizer::seed::SeedShape::RectangleForm>();
                return;
            case variant_index<randomizer::seed::SeedShape::form_t, randomizer::seed::SeedShape::CircleForm>():
                v = j.get<randomizer::seed::SeedShape::CircleForm>();
                return;
            default:
        }

        throw std::runtime_error("Invalid SeedShape shape type");
    }
};
NLOHMANN_JSON_NAMESPACE_END

#include "scene.h"
#include <mage/ui/environment.h>

namespace mage::entity {
    scene * scene::active_scene;

    std::vector<entity *> scene::get_entities_in_box(const math::aabb& box) {
        std::vector<entity *> result;
        for (auto& ent : entities) {
            if (ent->is_dead()) continue;
            if (box.overlaps(ent->world_transform() * ent->get_bounding_box())) result.push_back(ent.get());
        }
        return result;
    }

    std::vector<entity *> scene::get_entities_in_box(const math::aabb& box, const std::type_info& ec) {
        std::vector<entity *> result;
        for (auto& ent : entities) {
            if (ent->is_dead()) continue;
            if (!ent->lookup_component(ec)) continue;
            if (box.overlaps(ent->world_transform() * ent->get_bounding_box())) result.push_back(ent.get());
        }
        return result;
    }

    void scene::run() {
        scene * parent = active_scene;
        active_scene = this;

        while (true) {
            // Tick all entities
            if (ticking_entities) {
                for (auto& ent : entities) {
                    ent->tick();
                }
            }
            events.fire(evt::tick_event{});
            loop();
            // advance the global ticker
            ui::global_environment_cfg.timebase->loop();
            ++ticks;
            rtime += ui::global_environment_cfg.timebase->delta_t_seconds();
            // cleanup killed entities
            this->garbage_collect_entities();
            if (ui::global_environment_cfg.input->wants_to_exit() || wants_to_exit()) break;

            // If child has been created, run it
            if (child_scene) {
                child_scene->run();
                child_scene.reset();
                on_child_exited();
            }
        }

        active_scene = parent;
    }
}

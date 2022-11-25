#include "renderer.h"
#include "impl.h"

namespace mage::draw {
    void draw_scene(canvas &target, const camera &camera, entity::scene &scene) {
        for (auto* entity : scene.get_entities_in_box(camera.world_clip_box())) {
            auto rend = entity->lookup_component<renderer>();
            if (rend.expired()) continue;
            for (auto& piece : rend.lock()->pieces) {
                // DRAW THAT PIECE
            }
        }
    }
}

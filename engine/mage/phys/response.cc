#include "response.h"
#include "mage/data/format.h"

namespace mage::phys {
    auto stop_resp_serz = data::register_serializable<stop_response, collision_response>("mage::phys::stop_response");
    auto halt_resp_serz = data::register_serializable<halt_response, collision_response>("mage::phys::halt_response");
    auto slide_resp_serz = data::register_serializable<slide_response, collision_response>("mage::phys::slide_response");
    auto bounce_resp_serz = data::register_serializable<bounce_response, collision_response>("mage::phys::bounce_response");
    auto event_resp_serz = data::register_serializable<event_response, collision_response>("mage::phys::event_response");
    auto die_resp_serz = data::register_serializable<die_response, collision_response>("mage::phys::die_response");
}

#include "ephemeral.h"
#include "mage/entity/entity.h"
#include "mage/ui/environment.h"
#include "mage/data/format.h"

namespace mage::bhv {
    void limited_lifetime::tick() {
        lifetime += ui::global_environment_cfg.timebase->delta_t_seconds();
        if (lifetime > timeout) get_parent_entity()->kill();
    }

	auto ll_serz = mage::data::register_serializable<limited_lifetime, mage::entity::behaviour, mage::entity::component>("mage::bhv::limited_lifetime");
}

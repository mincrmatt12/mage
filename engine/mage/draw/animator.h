#pragma once

#include "mage/entity/component.h"
#include "renderer.h"

namespace mage::draw {
	struct animator : entity::behaviour {
		int period = 1;

		animator(std::vector<std::shared_ptr<renderable>> &&frames) : frames(frames) {
			if (frames.empty()) throw std::runtime_error("must have >=1 frame in animator");
		}

		struct params_t : data::params_base {
			std::vector<data::shared_ref<renderable>> frames;
			int period = 1;
			bool start_enabled = true;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(frames),
				POD_OPT_FIELD(period),
				POD_OPT_FIELD(start_enabled)
			);
		};

		static std::shared_ptr<animator> create_from_params(const params_t& pms, data::serializer& s) {
			std::vector<std::shared_ptr<renderable>> frames{};
			for (const auto& x : pms.frames) frames.push_back(s.resolve_reference(x));
			auto res = std::make_shared<animator>(std::move(frames));
			res->period = pms.period;
			res->enabled = pms.start_enabled;
			return res;
		}
		
		void disable_all() {
			for (auto& f : frames) f->enabled = false;
		}
	protected:
		void tick() override;
	private:
		int active_frame = 0;
		int next_cycle = 0;

		std::vector<std::shared_ptr<renderable>> frames;
	};
}

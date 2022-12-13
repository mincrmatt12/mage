#pragma once

#include "mage/entity/component.h"
#include "renderer.h"

namespace mage::draw {
	// Behaviour that cycles through a list of renderables.
	struct animator : entity::behaviour {
		double period = 0.05; // Delta-time in seconds between each frame.
		bool freeze_on_disable = true; // If true, disabling the animator keeps the current frame enabled. If false, all frame renderables are disabled when the animator
									   // is disabled.

		animator(std::vector<std::shared_ptr<renderable>> &&frames) : frames(frames) {
			if (frames.empty()) throw std::runtime_error("must have >=1 frame in animator");
		}

		struct params_t : data::params_base {
			std::vector<data::shared_ref<renderable>> frames;
			double period = 0.05;
			bool start_enabled = true;
			bool freeze_on_disable = true;

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(frames),
				POD_OPT_FIELD(period),
				POD_OPT_FIELD(start_enabled),
				POD_OPT_FIELD(freeze_on_disable)
			);
		};

		static std::shared_ptr<animator> create_from_params(const params_t& pms, data::serializer& s) {
			std::vector<std::shared_ptr<renderable>> frames{};
			for (const auto& x : pms.frames) frames.push_back(s.resolve_reference(x));
			auto res = std::make_shared<animator>(std::move(frames));
			res->period = pms.period;
			res->freeze_on_disable = pms.freeze_on_disable;
			res->set_enabled(pms.start_enabled);
			return res;
		}
		
		// Disable all frames.
		void disable_all() {
			for (auto& f : frames) f->enabled = false;
		}

	protected:
		void tick() override;
		void on_disable() override {
			if (!freeze_on_disable) disable_all();
		}
	private:
		int active_frame = 0;
		double next_cycle = 0;

		std::vector<std::shared_ptr<renderable>> frames;
	};
}

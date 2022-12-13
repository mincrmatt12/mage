#pragma once

#include "mage/entity/component.h"
namespace mage::bhv {
	struct limited_lifetime : mage::entity::behaviour {
		using params_t = data::wrapper_params<double>;

		double timeout = 2;
		static std::shared_ptr<limited_lifetime> create_from_params(const params_t& p, data::serializer&) {
			auto res = std::make_shared<limited_lifetime>();
			res->timeout = p.data;
			return res;
		}
	protected:
		void tick() override;
	private:
		double lifetime = 0;
	};
}

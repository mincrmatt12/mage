#pragma once

#include "mage/data/format.h"
#include "mage/data/node.h"
#include "mage/entity/scene.h"
#include "mage/prefab/prefab.h"
#include "mage/asset/cvt.h"

namespace mage::prefab {
	// An instance of a given entity factory list.
	struct instance {
		std::vector<std::shared_ptr<const entity_factory>> efs;
		// Components to add to the created entity.
		std::vector<std::shared_ptr<entity::component>> added;
		// Children to add to the created entity.
		std::vector<std::shared_ptr<entity::entity>> extra_children;
		// Transform of target entity.
		math::vec2 position{};
		math::vec2 scale{1};
		double angle{};
		// name
		std::string name{};

		struct params_t : data::params_base {
			std::vector<data::shared_ref<const entity_factory>> steps;
			std::vector<data::shared_ref<entity::component>> add;
			std::vector<data::shared_ref<entity::entity>> childs;
			math::vec2 position{};
			math::vec2 scale{1};
			double angle{};
			std::string name{};

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(steps),
				POD_OPT_FIELD(position),
				POD_OPT_FIELD(scale),
				POD_OPT_FIELD(angle),
				POD_OPT_FIELD(add),
				POD_OPT_FIELD(name),
				POD_OPT_FIELD(childs)
			);
		};
		static std::shared_ptr<instance> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<instance>();
			for (const auto& ef : pms.steps) res->efs.push_back(s.resolve_reference(ef));
			for (const auto& x : pms.add) res->added.push_back(s.resolve_reference(x));
			for (const auto& x : pms.childs) res->extra_children.push_back(s.resolve_reference(x));
			res->position = pms.position;
			res->scale = pms.scale;
			res->angle = pms.angle;
			res->name = pms.name;
			return res;
		}

		std::shared_ptr<entity::entity> create_entity_tree() const;
	};

	// Basic adapter types
	
	// Adds whatever a given `instance` produces as a child of the created entity.
	struct add_child_factory : entity_factory {
		using params_t = data::wrapper_params<data::shared_ref<instance>>;
		std::shared_ptr<instance> inner;

		static std::shared_ptr<add_child_factory> create_from_params(const params_t& pms, data::serializer& s) {
			auto res = std::make_shared<add_child_factory>();
			res->inner = s.resolve_reference(pms);
			return res;
		}

		void build(std::shared_ptr<entity::entity> &on) const override;
	};

	// A prefab is a loaded-from-disk entity factory that works precisely as if
	// it were a chunk of a level definition.
	struct prefab : entity_factory {
		prefab(const data::collection_node& cn);

		bool supports_layering() const override {return false;}
		void build(std::shared_ptr<entity::entity> &on) const override;
	private:
		// This is mutable as we change its loaded entities (but not the parameters) but are still logically const.
		mutable data::serializer loaded_collection_holder;

		// Placed in prefab definition files to indicate the root entity, either coming from a prefab instance or from a raw entity.
		struct root_marker {
			struct params_t : data::params_base {
				data::shared_ref<entity::entity> from_entity;
				data::unique_ref<instance> from_prefab;

				MAKE_POD_FRIEND_LOADER(params_t,
					POD_OPT_FIELD(from_entity),
					POD_OPT_FIELD(from_prefab)
				);
			};

			std::shared_ptr<entity::entity> as_ent;
			std::shared_ptr<instance> as_nested;

			static std::shared_ptr<root_marker> create_from_params(const params_t& pms, data::serializer& s) {
				auto res = std::make_shared<root_marker>();
				res->as_ent = s.resolve_reference(pms.from_entity);
				res->as_nested = s.resolve_reference(pms.from_prefab);
				if (!(res->as_ent || res->as_nested) || (res->as_ent && res->as_nested)) throw data::format_error("must have exactly one of from_entity or from_prefab");
				return res;
			}
		};

		static data::register_serializable<root_marker> rm_serz;
	};
	
	// Find all entities and prefab instances in the given loader and add them to the scene.
	void load_scene(data::serializer& loader, entity::scene& sc);

	// asset_provider which resolves external references to entity factories as prefabs.
	struct disk_prefab_adapter : mage::asset::asset_provider<entity_factory> {
	protected:
		std::shared_ptr<const entity_factory> do_load_from(asset::blob &from) override;
	};
}

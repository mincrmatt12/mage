#pragma once

#include <concepts>
#include <memory>

namespace mage::entity {
	// Forward declarations
	struct entity;

	// All facets inherit from this. It doesn't really do much other than act as a way for templates expecting facets to verify that they've
	// actually been given a facet type.
	struct facet_base {};

	template<typename T>
	concept facet = std::derived_from<T, facet_base>;

	// All components inherit from this.
	struct component : std::enable_shared_from_this<component> {
		virtual ~component() {};

		// Given some facet type Facet, return a weak_ptr to the implementation of that facet on this component, returning an empty
		// weak_ptr if the facet is not implemented, or if the facet is not being stored by a shared_ptr (see also: std::enable_shared_from_this).
		//
		// To just check if a given Facet is implemented, use facet_implemented
		template<facet Facet>
		std::weak_ptr<Facet> lookup_facet() noexcept {
			return std::static_pointer_cast<Facet>(do_lookup_facet(typeid(Facet)));
		}

		template<facet Facet>
		std::weak_ptr<const Facet> lookup_facet() const noexcept {
			return std::static_pointer_cast<Facet>(do_lookup_facet(typeid(Facet)));
		}

		// Return whether or not an implementation of the given facet exists for this component object. lookup_facet may still return an empty
		// ptr if the implementation itself is not stored in a shared_ptr (although in general Facets should be implemented by subclassing and
		// so this is analagous to the component itself being stored in a shared_ptr)
		template<facet Facet>
		bool facet_implemented() const noexcept {
			return do_facet_implemented(typeid(Facet));
		}

		// Return the number of facets implemented by this component.
		size_t facets_size() const noexcept {
			return do_facets_size();
		}

		// Return the nth facet, where 0 ≤ index < facets_size()
		const std::type_info& nth_facet(size_t index) const {
			return do_nth_facet(index);
		}
	protected:
		virtual std::weak_ptr<facet_base> do_lookup_facet(const std::type_info& base_name) noexcept {
			return {};
		}

		virtual std::weak_ptr<const facet_base> do_lookup_facet(const std::type_info& base_name) const noexcept {
			return {};
		}

		virtual bool do_facet_implemented(const std::type_info& base_name) const noexcept {
			return false;
		}

		virtual const std::type_info& do_nth_facet(size_t index) const {
			throw std::range_error("index >= facets_size()");
		}

		virtual size_t do_facets_size() const noexcept {
			return 0;
		}

		component& operator=(const component&) = default;
		component& operator=(component&&) = default;
	};

	// A component that specifically acts on an entity.
	struct entity_component : component {
		void attach(std::weak_ptr<entity> new_parent);

	protected:
		virtual void on_attach() {};

		std::weak_ptr<entity> parent;
	};

	// Components which provide facets should inherit from this instead of component directly, as it provides
	// useful implementations of the methods to query facets from entity.
	template<typename Base, facet... Facets>
		requires std::derived_from<Base, component>
	struct with_facets : Base, Facets... {
	protected:
		std::weak_ptr<facet_base> do_lookup_facet(const std::type_info& base_name) noexcept override {
			return std::const_pointer_cast<facet_base>(std::as_const(this)->do_lookup_facet(base_name)); // const_cast is justified as the
																										 // facets are subobjects of this
																										 // which we know to be non-const
		}

		std::weak_ptr<const facet_base> do_lookup_facet(const std::type_info &base_name) const noexcept override {
			const facet_base * result{};
			((typeid(Facets) == base_name ? (result = static_cast<const Facets *>(this), true) : false) || ...);
			if (!result) return Base::do_lookup_facet(base_name);
			return std::weak_ptr(this->weak_from_this(), result);
		}

		bool do_facet_implemented(const std::type_info &base_name) const noexcept override {
			return ((typeid(Facets) == base_name) || ...);
		}

		const std::type_info& do_nth_facet(size_t index) const override {
			if (index < sizeof...(Facets))
				return *((const std::type_info *[]){&typeid(Facets)...})[index];
			else
				return Base::do_nth_facet(index - sizeof...(Facets));
		}

		size_t do_facets_size() const noexcept override {
			return sizeof...(Facets) + Base::do_facets_size();
		}
	};
}

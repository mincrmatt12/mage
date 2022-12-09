#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <variant>
#include <concepts>
#include <vector>

// Base key/value storage type for serialized data in the MAGE engine.

namespace mage::data {
	// Base exception raised by all invalid data format problems.
	struct format_error : std::runtime_error {
		using std::runtime_error::runtime_error;
	};

	struct node;
	struct collection_node;
	struct object_node;

	// A serialized reference to another object with its associated key ID.
	struct ref_t {
		size_t key{};
	};

	// A serialized external asset reference.
	struct extern_ref_t {
		std::string key{};

		std::string domain() const;
		std::string name() const;
	};

	namespace detail {
		// value_t is implemented as a tagged union via std::variant.
		using basic_value_t = std::variant<
			std::monostate, // null
			int64_t,        // number (int)
			double,         // number (float)
			bool,           // boolean
			std::string,    // string
			ref_t,          // reference to other object
			extern_ref_t,   // reference to external data

			// The larger types are stored by unique_ptr both to keep value_t relatively small
			// and also because object_node contains a value_t itself so this avoid infinitely sized
			// objects.
			
			std::unique_ptr<collection_node>, // array
			std::unique_ptr<object_node>,     // typed object
			std::unique_ptr<node>             // compound
		>;

		template<typename T>
		concept is_node = std::same_as<T, node> || std::same_as<T, collection_node> || std::same_as<T, object_node>;

		template<typename T>
		concept is_node_ptr = is_node<typename T::element_type>;
	}

	struct value_t : detail::basic_value_t {
		static value_t new_array(); // easily create blank array
		static value_t new_object(); // easily create blank object
		static value_t new_compound(); // easily create blank compound

		template<typename ...Args>
		value_t(Args&& ...args) : detail::basic_value_t(std::forward<Args>(args)...) {
			// Ensure the type is not constructed with an empty unique_ptr
			if (!_validate()) throw std::runtime_error("cannot create null subnode pointer");
		}

		// Allow directly constructing from a collection_node without manually wrapping it in a unique_ptr.
		template<detail::is_node T>
		value_t(T&& t) : detail::basic_value_t(std::make_unique<T>(std::move(t))) {}

		// Return the underlying variant for use with std::visit
		auto& as_visitable() {
			return static_cast<detail::basic_value_t &>(*this);
		}

		// Return the underlying variant for use with std::visit
		const auto& as_visitable() const {
			return static_cast<const detail::basic_value_t &>(*this);
		}

		template<typename ...Args>
		auto operator=(Args&& ...args) {
			detail::basic_value_t::operator=(std::forward<Args>(args)...);
			if (!_validate()) {
				detail::basic_value_t::operator=(std::monostate{});
				throw std::runtime_error("cannot assign null subnode pointer");
			}
		}

		// Return true if this instance contains an int or double.
		bool holds_number() const {
			return std::holds_alternative<int64_t>(*this) || std::holds_alternative<double>(*this);
		}

		// Return the number held in this type as a integral or floating point type.
		template<typename Result>
			requires requires(int64_t x, double y) {
				static_cast<Result>(x);
				static_cast<Result>(y);
			}
		Result as_number() const {
			if (auto x = std::get_if<int64_t>(this); x) return static_cast<Result>(*x);
			else if (auto x = std::get_if<double>(this); x) return static_cast<Result>(*x);
			else throw std::runtime_error("as_number w/o number present.");
		}

		// value_t is truthy if it is not null.
		explicit operator bool() const {
			return !std::holds_alternative<std::monostate>(*this);
		}

		// Does this value_t hold a compound/nested value?
		bool holds_subnode() const {
			return std::visit([](const auto& x){ return detail::is_node_ptr<std::decay_t<decltype(x)>>; }, as_visitable());
		}

		// Does this value_t hold a nested value of the given type.
		template<detail::is_node T>
		bool holds_subnode_of() const {
			return std::visit([](const auto& x){ return std::is_same_v<std::unique_ptr<T>, std::decay_t<decltype(x)>>; }, as_visitable());
		}

		// Return a reference to the underlying sub-value of the given type.
		template<detail::is_node Result>
		Result& as_subnode() {
			return *std::get<std::unique_ptr<Result>>(*this);
		}

		// Return a reference to the underlying sub-value of the given type.
		template<detail::is_node Result>
		const Result& as_subnode() const {
			return *std::get<std::unique_ptr<Result>>(*this);
		}

	private:
		bool _validate() const {
			return std::visit([](const auto& x) { 
				using T = std::decay_t<decltype(x)>;
				if constexpr (detail::is_node_ptr<T>) {
					return (bool)x;
				}
				else return true;
			}, as_visitable());
		}
	};

	// A compound node formed of key/value pairs.
	struct node {
		std::unordered_map<std::string, value_t> data{};
	};

	// A collection node formed of a vector of values.
	struct collection_node {
		std::vector<value_t> data{};
	};

	// A declaration of a typed object with some parameters and a reference key. Generally only
	// present as a child of a root collection node although clients not using the serializer interface
	// can use this for other purposes.
	struct object_node {
		std::string type_name{};
		size_t key{};
		value_t data{};
	};
	
};

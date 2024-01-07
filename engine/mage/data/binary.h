#pragma once

#include "node.h"
#include <bit>
#include <cstring>
#include <ostream>
#include <algorithm>

// A binary encoder/decoder for value_t key/value trees. While some care is made to ensure the resultant
// blob is readable on multiple systems regarding endianness, the data is mostly directly copied from the
// platform's native representation. While pretty much everything in existence uses 2's complement and IEEE-754,
// the types here make no guarantee of this. As a result, this is mostly useful for storing assets baked into a 
// certain build in a smaller and faster to decode way than the more compatible methods in plain.h

namespace mage::data {
	namespace detail {
		// The format is very simple. Each value_t is represnted as a one byte type code (see type_code) followed by its contents.
		// Varints are stored LSB first in chunks of 7 bits, with the 8th bit being a continuation flag.

		enum type_code : uint8_t {
			TypeNull = 0, // Null has no content.
			TypeInt = 1, // Int is followed by a 64-bit unsigned integer encoded in little-endian.
			TypeDouble = 2, // Double is followed by a 64-bit IEEE-754 double encoded in little-endian.
			TypeBool = 3, // Bool is followed by a single byte of either 0/1.
			TypeStr = 4, // Str is followed by a varint unsigned length + the contents of the string.
			TypeRef = 5, // Ref is followed by a varint unsigned reference key ID.
			TypeComp = 6, // A compound is followed by varintbit unsigned length, then that many pairs of strings and values.
			TypeObj = 7, // An object declaration is encoded as a varint key ID, the type name as a string and then the value for the params.
			TypeColl = 8, // A collection/array is stored as a varint length followed by that many values.
			TypeExtern = 9, // An external reference is stored like a string.
		};

		template<std::input_iterator I, std::sentinel_for<I> S>
			requires std::convertible_to<std::iter_value_t<I>, char>
		struct reader {
			reader(I pos, S end) : pos(pos), end(end) {}

			// Read N bytes into the given buffer.
			void fill(size_t N, std::byte * buf) {
				while (N--) {
					if (pos == end) throw format_error("EOF while reading bytes");
					*buf++ = static_cast<std::byte>(*pos++);
				}
			}

			// Read the given integer/floating point type.
			template<typename T>
				requires std::integral<T> || std::floating_point<T>
			T get_primitive() {
				std::byte raw[sizeof(T)]{};
				fill(sizeof(T), raw);
				if (std::endian::native == std::endian::big) std::reverse(raw, raw + sizeof(T));
				T res;
				std::memcpy(&res, raw, sizeof(T));
				return res;
			}

			// Read a variable int size, used for lengths
			size_t read_varint() {
				size_t result = 0;
				uint8_t c; int pos = 0;
				do {
					c = get_primitive<uint8_t>();
					result |= c << (pos++ * 7);
				} while (c & 0x80);
				return result;
			}

			// Read a string.
			std::string get_string() {
				auto length = read_varint();
				std::string result; result.reserve(length);
				while (length--) {
					if (pos == end) throw format_error("EOF in string");
					result.push_back(static_cast<char>(*pos++));
				}
				return result;
			}

			// Read an arbitrary value recursively.
			value_t read_value() {
				type_code tc = static_cast<type_code>(get_primitive<uint8_t>());
				switch (tc) {
					case TypeNull:
						return value_t{};
					case TypeInt:
						return value_t{get_primitive<int64_t>()};
					case TypeDouble:
						return value_t{get_primitive<double>()};
					case TypeBool:
						return value_t{get_primitive<uint8_t>() == 1};
					case TypeStr:
						return value_t{get_string()};
					case TypeRef:
						return value_t{ref_t{read_varint()}};
					case TypeExtern:
						return value_t{extern_ref_t{get_string()}};
					case TypeComp:
						{
							auto length = read_varint();
							auto res = value_t::new_compound();
							auto& comp = res.as_subnode<node>();
							comp.data.reserve(length);
							for (size_t i = 0; i < length; ++i) {
								auto&& k = get_string();
								auto&& v = read_value();
								comp.data.emplace(std::move(k), std::move(v));
							}
							return res;
						}
					case TypeObj:
						{
							auto res = value_t::new_object();
							auto& obj = res.as_subnode<object_node>();
							obj.key = read_varint();
							obj.type_name = get_string();
							obj.data = read_value();
							return res;
						}
					case TypeColl:
						{
							auto length = read_varint();
							auto res = value_t::new_array();
							auto& comp = res.as_subnode<collection_node>();
							comp.data.reserve(length);
							for (size_t i = 0; i < length; ++i) {
								comp.data.push_back(read_value());
							}
							return res;
						}
					default:
						throw format_error("Invalid type code");
				}
			}
		private:
			I pos;
			S end;
		};

		struct writer {
			writer(std::ostream& os) : pos(os) {}

			// Write N bytes to the stream.
			void fill(size_t N, const std::byte * buf) {
				pos.write(reinterpret_cast<const char *>(buf), N);
			}

			// Store the given integer/floating point primitive type.
			template<typename T>
				requires std::integral<T> || std::floating_point<T>
			void store_primitive(T x) {
				std::byte raw[sizeof(T)]{};
				std::memcpy(raw, &x, sizeof(T));
				if (std::endian::native == std::endian::big) std::reverse(raw, raw + sizeof(T));
				fill(sizeof(T), raw);
			}

			// Store the given string.
			void store_string(const std::string& s) {
				store_varint(s.size());
				pos.write(s.data(), s.size());
			}

			// Store a type_code enum value.
			void store_tc(type_code tc) {
				store_primitive<uint8_t>(static_cast<uint8_t>(tc));
			}

			// Write a varint (used for size)
			void store_varint(size_t vi) {
				do {
					uint8_t low = (vi & 0x7f);
					vi >>= 7;
					if (vi) low |= 0x80;
					pos.write((char *)&low, 1);
				} while (vi);
			}

			// Store the given value recursively.
			void write_value(const value_t& vt) {
				std::visit([&]<typename T>(const T& x){
					if constexpr (std::is_same_v<T, std::monostate>) {
						store_tc(TypeNull);
					}
					else if constexpr (std::is_same_v<T, int64_t> || std::is_same_v<T, double>) {
						store_tc(std::is_same_v<T, int64_t> ? TypeInt : TypeDouble);
						store_primitive(x);
					}
					else if constexpr (std::is_same_v<T, bool>) {
						store_tc(TypeBool);
						store_primitive<uint8_t>(x == true ? 1 : 0);
					}
					else if constexpr (std::is_same_v<T, std::string>) {
						store_tc(TypeStr);
						store_string(x);
					}
					else if constexpr (std::is_same_v<T, ref_t>) {
						store_tc(TypeRef);
						store_varint(x.key);
					}
					else if constexpr (std::is_same_v<T, std::unique_ptr<node>>) {
						store_tc(TypeComp);
						const node& comp = *x;
						store_varint(comp.data.size());
						for (const auto& [key, val] : comp.data) {
							store_string(key);
							write_value(val);
						}
					}
					else if constexpr (std::is_same_v<T, std::unique_ptr<object_node>>) {
						store_tc(TypeObj);
						const object_node& ob = *x;
						store_varint(ob.key);
						store_string(ob.type_name);
						write_value(ob.data);
					}
					else if constexpr (std::is_same_v<T, std::unique_ptr<collection_node>>) {
						store_tc(TypeColl);
						const collection_node& coll = *x;
						store_varint(coll.data.size());
						for (const auto& v : coll.data) {
							write_value(v);
						}
					}
					else if constexpr (std::is_same_v<T, extern_ref_t>) {
						store_tc(TypeExtern);
						store_string(x.key);
					}
				}, vt.as_visitable());
			}
		private:
			std::ostream &pos;
		};
	}

	// Read from an iterator of chars a value_t encoded in the binary format. Supports iterators to allow
	// for baked-in const arrays of game data.
	template<std::input_iterator I, std::sentinel_for<I> S>
		requires std::convertible_to<std::iter_value_t<I>, char>
	value_t read_from_stream(I begin, S end) {
		return detail::reader(begin, end).read_value();
	}

	// Write the given value to the ostream in the binary format.
	inline void write_to_stream(const value_t& v, std::ostream& os) {
		return detail::writer(os).write_value(v);
	}
}

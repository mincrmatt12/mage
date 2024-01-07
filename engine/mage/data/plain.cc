#include "plain.h"
#include <istream>
#include <algorithm>

// This is a fairly simple recursive parser for the MAGE data format.
//
// Files are either a single value or a list of object values.
//
// A value is either:
//    true
//    false
//    null
//
// or it is #<ref> = <object type> <value>      declaring an object value
//          [ <value>, <value>, ... ]           declaring a list
//          { <key opt str> = <value>, ... }    declaring a compound value
//          @<ref>                              referring to a previously declared object value.

namespace mage::data {
	// Read a single value in the text format from the given stream.
	value_t read_text_value(std::istream& is);

	// Read an escaped string from the stream.
	std::string read_escaped(std::istream& is) {
		is >> std::ws;
		auto delim = is.get();
		if (delim != '"' && delim != '\'') throw format_error("Invalid string delimiter");

		std::string res;
		
		while (is.peek() != delim) {
			if (is.eof()) throw format_error("EOF while reading string");
			if (is.peek() != '\\') res.push_back(is.get());
			else {
				is.get();
				switch (auto x = is.get()) {
					case 'b': res.push_back('\b'); break;
					case 'f': res.push_back('\f'); break;
					case 'n': res.push_back('\n'); break;
					case 'r': res.push_back('\r'); break;
					case 't': res.push_back('\t'); break;
					default: res.push_back(x); break;
				}
			}
		}
		is.get();

		return res;
	}

	// Read a name from the file: either an unquoted whitespace-delimited chunk of characters or a string.
	std::string read_name(std::istream& is) {
		if (!(is >> std::ws)) throw format_error("EOF while reading name");
		if (is.peek() == '"' || is.peek() == '\'') return read_escaped(is);
		std::string result; is >> result; return result;
	}

	// Read a typed object declaration from the stream.
	value_t read_obj_value(std::istream& is) {
		if (is.peek() != '#') throw format_error("Invalid start of object, not #");
		is.get();
		auto res = value_t::new_object();
		auto &obj = res.as_subnode<object_node>();
		is >> obj.key;
		is >> std::ws;
		if (is.peek() != '=') throw format_error("Invalid assignment for object, not =");
		is.get();
		obj.type_name = read_name(is);
		obj.data = read_text_value(is);
		return res;
	}

	// Read a list/array declaration from the stream.
	value_t read_array_value(std::istream& is) {
		if (is.peek() != '[') throw format_error("Invalid start of array, not [");
		auto res = value_t::new_array();
		auto &arr = res.as_subnode<collection_node>();
		do {
			is.get();
			is >> std::ws;
			if (is.peek() == ']') {
				is.get();
				return res;
			}
			arr.data.push_back(read_text_value(is));
			is >> std::ws;
		} while (is.peek() == ',');
		if (is.peek() != ']') throw format_error("Invalid end of array, not ]");
		is.get();
		return res;
	}

	// Read a compound value declaration from the stream.
	value_t read_compound_value(std::istream& is) {
		if (is.peek() != '{') throw format_error("Invalid start of compound, not {");
		auto res = value_t::new_compound();
		auto &arr = res.as_subnode<node>();
		do {
			is.get();
			is >> std::ws;
			if (is.peek() == '}') {
				is.get();
				return res;
			}
			auto&& name = read_name(is);
			is >> std::ws;
			if (is.get() != '=') throw format_error("Invalid assignment in compound, not =");
			auto&& val = read_text_value(is);
			arr.data.emplace(std::move(name), std::move(val));
			is >> std::ws;
		} while (is.peek() == ',');
		if (is.peek() != '}') throw format_error("Invalid end of compound, not }");
		is.get();
		return res;
	}

	// Read a numeric value from the stream, keeping it as an integer if it has no decimal part otherwise returning it
	// as a floating-point value. This is based somewhat on my JSON parser I wrote at https://g.mm12.xyz/MSign/blob/master/esp/main/json.cpp.
	value_t read_text_number(std::istream &is) {
		bool negative = false;
		int fractional_offs = 0;
		int64_t integer = 0;
		double whole = 0.0;
		bool isint = true;

		if (!(is >> std::ws)) throw format_error("EOF while reading number");

		if (is.peek() == '-') {
			is.get();
			negative = true;
			if (!(is >> std::ws)) throw format_error("EOF while reading number");
		}

		if (is.peek() == '0') {
			is.get();
			if (!(is >> std::ws)) throw format_error("EOF while reading number");
		}
		else {
			if (is.peek() > '9' || is.peek() < '1') throw format_error("unexpected zeroes in number");
			while (is) {
				if (is.peek() >= '0' && is.peek() <= '9') {
					integer *= 10;
					integer += is.get() - '0';
				}
				else {
					goto ok;
				}
			}
			throw format_error("EOF while reading number");
		}
ok:
		// Check if we have to do a fractional part
		if (!(is >> std::ws)) throw format_error("EOF while reading number");
		if (is.peek() == '.') {
			whole = integer;
			isint = false;
			is.get();
			if (!(is >> std::ws)) throw format_error("EOF while reading number");
			while (is) {
				if (is.peek() >= '0' && is.peek() <= '9') {
					whole *= 10;
					whole += is.get() - '0';
				}
				else {
					goto ok2;
				}

				fractional_offs += 1;
			}
			throw format_error("EOF while reading number");
ok2:
			for (int i = 0; i < fractional_offs; ++i) whole /= 10;
		}

		if (isint) {
			return value_t(negative ? -integer : integer);
		}
		else {
			return value_t(negative ? -whole : whole);
		}
	}

	// Read a use of a reference in the format @123
	value_t read_ref_value(std::istream& is) {
		if (is.peek() != '@') throw format_error("Ref does not start with @");
		ref_t ref;
		is.get();
		is >> ref.key;
		return value_t(ref);
	}

	value_t read_text_value(std::istream& is) {
		if (!(is >> std::ws)) throw format_error("EOF while reading value");
		switch (is.peek()) {
			case '#': return read_obj_value(is);
			case '[': return read_array_value(is);
			case '{': return read_compound_value(is);
			case '"': 
				 return value_t(read_escaped(is));
			case '\'':
                 {
                     is.get();
                     auto chr = is.get();
                     is.get();
                     return value_t(int64_t(chr));
                 }
			case '@':
				 return read_ref_value(is);
            case '!':
                 is.get();
                 return value_t(extern_ref_t{read_name(is)});
			case '-':
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				 return read_text_number(is);
			
			default: break;
		}
		// Otherwise, it must be a keyword.
		std::string word;
		while (is.peek() >= 'a' && is.peek() <= 'z') word.push_back(is.get());
		if (word == "true") return value_t(true);
		if (word == "false") return value_t(false);
		if (word == "null") return value_t();
		throw format_error("Unknown keyword: " + word);
	}

	value_t read_from_text(std::istream& is) {
        try {
            // Consume all whitespace
            if (!(is >> std::ws)) return value_t{}; // empty
            // Check first character for either object or #; other top level array is discarded
            if (is.peek() != '#') return read_text_value(is);
            // Otherwise, we're reading a normal homogenous clump of objects; load them all.
            auto res = value_t::new_array();
            auto& arr = res.as_subnode<collection_node>();
            while (true) {
                is >> std::ws;
                if (is.eof()) return res;
                while (is.peek() == ';') {
                    while (is.get() != '\n' && is) continue;
                    is >> std::ws;
                }
                arr.data.push_back(read_text_value(is));
            }
        } catch (const format_error &e) {
            std::string next_bit;
            is >> next_bit;
            throw format_error(std::string(e.what()) + " (near " + next_bit + ")");
        }
	}

	// Like space_generator from the wc implementation way back in A1. Prints a comma if it's not the first time it's been ostream<<'d
	struct comma_generator {
		friend std::ostream& operator<<(std::ostream& os, comma_generator& sg) {
			if (!sg.first_column) {
				sg.first_column = true;
				return os;
			}
			return os << ',';
		}
	private:
		bool first_column = false;
	};

	// Can we print this text without quotes or should we escape it?
	bool needs_escape(const std::string& s) {
		return std::any_of(s.begin(), s.end(), [](char c){
			return !(
				std::isalpha(c) || std::isdigit(c) || c == ':' || c == '_'
			);
		});
	}

	// Write the given string as an escaped string literal.
	void write_escaped(const std::string& s, std::ostream& os) {
		os << '"';
		for (char c : s) {
			if (c == '\n') os << "\\n";
			else if (c == '\r') os << "\\r";
			else if (c == '\f') os << "\\f";
			else if (c == '\b') os << "\\b";
			else if (c == '\t') os << "\\t";
			else if (c == '\\') os << "\\\\";
			else if (c == '"') os << "\\\"";
			else os << c;
		}
		os << '"';
	}

	// Write the given string as a raw name if possible or escape it and print a string literal.
	void write_name(const std::string& s, std::ostream& os) {
		if (needs_escape(s)) write_escaped(s, os); else os << s;
	}

	// Write a single value in the plain text format to the stream.
	void write_text_value(const value_t& vt, std::ostream& os, int indent=0) {
		if (vt.holds_subnode_of<collection_node>()) {
			os << "[";
			comma_generator cg;
			for (const auto& subn : vt.as_subnode<collection_node>().data) {
				os << cg << "\n" << std::string(indent + 2, ' ');
				write_text_value(subn, os, indent + 2);
			}
			os << "\n" << std::string(indent, ' ') << "]";
		}
		else if (vt.holds_subnode_of<node>()) {
			os << "{";
			comma_generator cg;
			for (const auto& [nm, subn] : vt.as_subnode<node>().data) {
				os << cg << "\n" << std::string(indent + 2, ' ');
				write_name(nm, os);
				os << " = ";
				write_text_value(subn, os, indent + 2);
			}
			os << "\n" << std::string(indent, ' ') << "}";
		}
		else if (vt.holds_subnode_of<object_node>()) {
			const auto& obj = vt.as_subnode<object_node>();
			os << "#" << obj.key << " = ";
			write_name(obj.type_name, os) ;
			os << " ";
			write_text_value(obj.data, os, indent);
		}
		else {
			std::visit([&](const auto& x){
				using T = std::decay_t<decltype(x)>;
                if constexpr (std::integral<T> || std::floating_point<T>) {
                    os << x;
                }
                else if constexpr (std::is_same_v<T, bool>) {
                    os << (x ? "true" : "false");
                }
                else if constexpr (std::is_same_v<T, std::string>) {
                    write_escaped(x, os);
                }
                else if constexpr (std::is_same_v<T, ref_t>) {
                    os << "@" << x.key;
                }
                else if constexpr (std::is_same_v<T, extern_ref_t>) {
                    os << "!";
                    write_name(x.key, os);
                }
                else {
                    os << "null";
                }
			}, vt.as_visitable());
		}
	}

	// Write the root value to the given ostream. If it is a collection of object_nodes, write them inline, otherwise
	// write just the object representation.
	void write_to_text(const value_t& vt, std::ostream& os) {
		if (vt.holds_subnode_of<collection_node>()) {
			const auto& coll = vt.as_subnode<collection_node>();
			if (!coll.data.empty() && coll.data.front().holds_subnode_of<object_node>()) {
				for (const auto& obj : coll.data) {
					write_text_value(obj, os);
					os << "\n";
				}
				return;
			}
		}
		write_text_value(vt, os);
	}
}

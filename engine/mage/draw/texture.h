#pragma once

#include "mage/draw/canvas.h"
#include <memory>
namespace mage::draw {
	// A texture is a factory (in effect, in practice it's more like a holder for const ref to) for canvases.
	
	struct texture {
		virtual ~texture() {};

		virtual std::shared_ptr<const canvas> get_image() const = 0;
	};

	// There a couple of built in texture sources:
	// - Monochrome: expects just strings of characters (optionally masking one of them)
	// - Paletted: supports up to 26 colors
	// - Map: list of (x, y, c) pairs + w/h + bg fill
	//
	// - Raw: initializes from an existing canvas (not deserializable, useful for render targets for example)
	
	struct raw_texture : texture {
		raw_texture(const canvas& c);

		std::shared_ptr<const canvas> get_image() const override {
			return cnvs;
		}
	private:
		std::shared_ptr<memory_backed_canvas> cnvs;
	};

	struct monochrome_texture : raw_texture {
		struct params_t : data::params_base {
			character color;
			std::vector<std::string> data;
			bool mask = true; // If set, any character matching mask_char will be transparent.
			char mask_char = ' ';

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(color),
				POD_FIELD(data),
				POD_OPT_FIELD(mask),
				POD_OPT_FIELD(mask_char)
			);

			memory_backed_canvas build() const;
		};
		
		monochrome_texture(const params_t& pms) : raw_texture(pms.build()) {}
		static std::shared_ptr<monochrome_texture> create_from_params(const params_t& pms, data::serializer&) {
			return std::make_shared<monochrome_texture>(pms);
		}
	};
	
	struct paletted_texture : raw_texture {
		struct params_t : data::params_base {
			std::vector<character> colors;
			std::vector<std::string> data;
			std::vector<std::string> palette; // Colors are indexed into .colors with letters: a represents the first color and so on.
			bool mask = true;
			char mask_char = ' ';

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(colors),
				POD_FIELD(palette),
				POD_FIELD(data),
				POD_OPT_FIELD(mask),
				POD_OPT_FIELD(mask_char)
			);

			memory_backed_canvas build() const;
		};
		
		paletted_texture(const params_t& pms) : raw_texture(pms.build()) {}
		static std::shared_ptr<paletted_texture> create_from_params(const params_t& pms, data::serializer&) {
			return std::make_shared<paletted_texture>(pms);
		}
	};
	
	struct map_texture : raw_texture {
		struct char_loc_t {
			int x; int y; character c;
			MAKE_POD_FRIEND_LOADER(char_loc_t,
				POD_FIELD(x), POD_FIELD(y), POD_FIELD(c)
			);
		};

		struct params_t : data::params_base {
			int width, height;
			std::vector<char_loc_t> data;
			character fill{.m = false};

			MAKE_POD_FRIEND_LOADER(params_t,
				POD_FIELD(width),
				POD_FIELD(height),
				POD_FIELD(data),
				POD_OPT_FIELD(fill)
			);

			memory_backed_canvas build() const;
		};
		
		map_texture(const params_t& pms) : raw_texture(pms.build()) {}
		static std::shared_ptr<map_texture> create_from_params(const params_t& pms, data::serializer&) {
			return std::make_shared<map_texture>(pms);
		}
	};
}

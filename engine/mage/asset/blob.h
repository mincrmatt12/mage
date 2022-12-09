#pragma once

#include "mage/util/iters.h"
#include <istream>
#include <memory>

namespace mage::asset {
	struct blob {
		const enum kind {
			BlobFStream,
			BlobMemory
		} backed_by;

		const enum fmt {
			FmtBinaryMAGE,
			FmtPlainMAGE,
			FmtUnknown
		} file_format;

		// Always works, but may copy stuff into ram unnecessarily (rip spanstream)
		std::istream& get_as_stream();
		// Only returns if backed_by == BlobMemory
		util::subrange<const uint8_t *> get_as_memory();

		blob(fmt f, std::unique_ptr<std::istream> &&strm) : backed_by(BlobFStream), file_format(f), strm(std::move(strm)) {}
		blob(fmt f, const uint8_t * begin, const uint8_t * end) : backed_by(BlobMemory), file_format(f), begin(begin), end(end) {}
	private:
		std::unique_ptr<std::istream> strm;
		const uint8_t * begin, * end;
	};
}

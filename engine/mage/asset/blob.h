#pragma once

#include "mage/util/iters.h"
#include <istream>
#include <memory>

namespace mage::asset {
	// A blob is an abstraction over either an iostream or data already stored in memory (typically in rodata compiled into the binary).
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

		// Virtual file name
		const std::string file_name;

		// Always works, but may copy stuff into ram unnecessarily (rip spanstream)
		std::istream& get_as_stream();
		// Only works if backed_by == BlobMemory
		util::subrange<const uint8_t *> get_as_memory();

		blob(fmt f, const std::string& name, std::unique_ptr<std::istream> &&strm) : backed_by(BlobFStream), file_format(f), file_name(name), strm(std::move(strm)) {}
		blob(fmt f, const std::string& name, const uint8_t * begin, const uint8_t * end) : backed_by(BlobMemory), file_format(f), file_name(name), begin(begin), end(end) {}
	private:
		std::unique_ptr<std::istream> strm;
		const uint8_t * begin, * end;
	};
}

#include "blob.h"

#include <sstream>

namespace mage::asset {
    std::istream& blob::get_as_stream() {
        if (backed_by == BlobMemory && !strm) {
            strm = std::make_unique<std::istringstream>(std::string((const char *)begin, end - begin));
        }
        return *strm;
    }

    util::subrange<const uint8_t *> blob::get_as_memory() {
        if (backed_by != BlobMemory) throw std::logic_error("cannot get memory from fstream");
        return {begin, end};
    }
}

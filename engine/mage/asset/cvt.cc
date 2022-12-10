#include "cvt.h"
#include <mage/data/plain.h>
#include <mage/data/binary.h>

namespace mage::asset {
    data::value_t load_from_blob(blob &blb) {
        try {
            switch (blb.file_format) {
                default: throw data::format_error("unsupported format, not binarymage/plainmage");
                case blob::FmtPlainMAGE:
                    return data::read_from_text(blb.get_as_stream());
                case blob::FmtBinaryMAGE:
                    {
                        if (blb.backed_by == blb.BlobMemory) {
                            auto dat = blb.get_as_memory();
                            return data::read_from_stream(dat.begin(), dat.end());
                        }
                        else {
                            auto& str = blb.get_as_stream();
                            return data::read_from_stream(std::istreambuf_iterator(str), std::istreambuf_iterator<char>());
                        }
                    }
            }
        }
        catch (const data::format_error& e) {
            throw data::format_error("error in " + blb.file_name + ": " + e.what());
        }
    }
}

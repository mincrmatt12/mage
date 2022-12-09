#include "external.h"

namespace mage::data {
    external_resolver*& default_external_source() {
        static external_resolver dummy_resolver;
        static external_resolver* src = &dummy_resolver;

        return src;
    }
}

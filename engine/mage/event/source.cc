#include "source.h"

namespace mage::event {
    source_base::~source_base() {
        if (p_token) {
            global_event_queue.free_source(p_token);
        }
    }

    size_t source_base::event_source_token() {
        if (p_token) return p_token;
        return p_token = global_event_queue.allocate_source_token();
    }

    
}

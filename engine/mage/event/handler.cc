#include "handler.h"
#include "mage/event/queue.h"

namespace mage::event {
    handler_base::handler_base() : token(global_event_queue.allocate_handler_token()) {}

    handler_base::~handler_base() {
        global_event_queue.free_handler(token);
    }
}

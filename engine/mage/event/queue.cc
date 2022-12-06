#include "queue.h"

namespace mage::event {
    event_queue global_event_queue;

    struct any_ti {
        size_t token;

        auto operator<=>(const token_pair& t) const {return token <=> t.first;}
    };

    subscription event_queue::enregister(const token_pair &source, const token_pair &handler, void *handler_address) {
        source_handler_lists[source].emplace_front(handler, handler_address);
        auto handler_record = source_handler_lists[source].begin();
        handler_source_lists[handler].emplace_front(source);
        auto source_record = handler_source_lists[handler].begin();

        handler_record->handler_reg_pos = source_record;
        source_record->source_reg_pos = handler_record;

        return {
            *handler_record,
            *source_record
        };
    }

    void event_queue::free_handler(const token_pair& t) {
        if (!has_sources(t)) return;
        for (auto& record : handler_source_lists[t]) {
            source_handler_lists[record.source_id].erase(record.source_reg_pos);
        }
        handler_source_lists.erase(t);
    }

    void event_queue::free_source(const token_pair& t) {
        if (!has_handlers(t)) return;
        for (auto& record : source_handler_lists[t]) {
            handler_source_lists[record.handler_id].erase(record.handler_reg_pos);
            cleanup_handler(record.handler_id);
        }
        source_handler_lists.erase(t);
    }

    void event_queue::free_handler(size_t token) {
        auto entries = handler_source_lists.equal_range(any_ti{token});
        for (auto it = entries.first; it != entries.second; ++it) {
            for (auto& record : it->second) {
                source_handler_lists[record.source_id].erase(record.source_reg_pos);
            }
        }
        handler_source_lists.erase(entries.first, entries.second);
    }

    void event_queue::free_source(size_t token) {
        auto entries = source_handler_lists.equal_range(any_ti{token});
        for (auto it = entries.first; it != entries.second; ++it) {
            for (auto& record : it->second) {
                handler_source_lists[record.handler_id].erase(record.handler_reg_pos);
                cleanup_handler(record.handler_id);
            }
        }
        source_handler_lists.erase(entries.first, entries.second);
    }

    void event_queue::unregister(const subscription &subscription_record) {
        if (!source_handler_lists.contains(subscription_record.source.source_id) || !handler_source_lists.contains(subscription_record.handler.handler_id)) return;
        source_handler_lists[subscription_record.source.source_id].erase(subscription_record.source.source_reg_pos);
        handler_source_lists[subscription_record.handler.handler_id].erase(subscription_record.handler.handler_reg_pos);
        cleanup_handler(subscription_record.handler.handler_id);
    }

    void event_queue::cleanup_handler(const token_pair &id) {
        if (handler_source_lists.contains(id) && handler_source_lists.at(id).size() == 0) handler_source_lists.erase(id);
        if (!free_handlers.contains(id.first)) return;
        auto entries = handler_source_lists.equal_range(any_ti{id.first});
        if (entries.first == entries.second) free_handlers.erase(id.first);
    }

    std::shared_ptr<handler_base> event_queue::lock_handler(size_t id) {
        if (free_handlers.contains(id)) return free_handlers.at(id);
        return {};
    }

    void event_queue::reference_free_handler(const std::shared_ptr<handler_base> &fh) {
        free_handlers.insert(std::make_pair(fh->token, fh));
    }

    void event_queue::unreference_free_handler(size_t id) {
        free_handlers.erase(id);
    }
}

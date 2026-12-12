/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

/*
 * Private header of QWindowKit. The header is not part of the QWindowKit API and can change or
 * be removed in any version without notice.
 */

#include <QtCore/QList>
#include <QtCore/QVarLengthArray>

#include <algorithm>
#include <atomic>
#include <memory>
#include <utility>

namespace QWK {

    namespace Private {

        /*
         * Registration, nested iteration and lifetime state shared by NativeEventDispatcher
         * and SharedEventDispatcher. The two filter bases have independent owner pointers.
         */
        template <class Filter>
        class EventDispatchState {
        public:
            EventDispatchState() = default;

            /** @brief Registration of a filter in at most one dispatcher of this type. */
            class Registration {
            protected:
                Registration() = default;
                ~Registration() {
                    if (m_owner)
                        m_owner->remove(this);
                }

                [[nodiscard]] bool isRegistered() const {
                    return m_owner != nullptr;
                }

            private:
                friend class EventDispatchState;
                static inline std::atomic<quint64> serial = 0;
                EventDispatchState *m_owner = nullptr;
                const quint64 m_identity = serial.fetch_add(1, std::memory_order_relaxed);

                Q_DISABLE_COPY_MOVE(Registration)
            };

            ~EventDispatchState() {
                *m_alive = false;
                for (Registration *filter : std::as_const(m_filters)) {
                    if (filter)
                        filter->m_owner = nullptr;
                }
            }

            void install(Filter *filter) {
                if (!filter || filter->m_owner)
                    return;
                m_filters.append(filter);
                filter->m_owner = this;
            }

            // A tombstone keeps the indexes of all active frames valid until dispatch ends.
            void remove(Registration *filter) {
                if (!filter || filter->m_owner != this)
                    return;
                const qsizetype index = m_filters.indexOf(filter);
                Q_ASSERT(index >= 0);
                if (m_depth > 0)
                    m_filters[index] = nullptr;
                else
                    m_filters.removeAt(index);
                filter->m_owner = nullptr;
            }

            /*
             * Invokes the callback for each filter until a callback returns true. Returns true
             * if a callback consumed the event or destroyed the owning dispatcher, and false
             * otherwise.
             */
            template <class Callback>
            bool dispatch(Callback callback) {
                /*
                 * A callback may install or remove filters, including itself, and may re-enter
                 * this function. Iteration therefore uses indexes and reads the size on every
                 * step. Removals leave tombstones until the outermost frame returns. A filter
                 * installed during a dispatch takes part in the same dispatch. A list iterator
                 * or element reference is never kept across a callback, because the callback
                 * may reallocate the list.
                 *
                 * A filter that is removed and installed again during a dispatch is appended
                 * behind the current index. Each dispatch invokes a filter at most once, because
                 * a filter that installs itself again on every invocation otherwise prevents the
                 * dispatch from terminating.
                 *
                 * A callback may destroy the owning dispatcher, and a new dispatcher may be
                 * constructed at the same address immediately. The liveness token belongs to one
                 * dispatcher lifetime instead of an address. After the owner is destroyed, this
                 * function returns without accessing any member and reports the event as
                 * consumed, because the caller must not continue through its destroyed context.
                 */
                const auto alive = m_alive;
                ++m_depth;
                bool filtered = false;
                // A new filter can occupy the address of a previously invoked filter.
                QVarLengthArray<quint64, 8> invoked;
                for (qsizetype i = 0; i < m_filters.size(); ++i) {
                    Registration *filter = m_filters.at(i);
                    if (!filter || std::find(invoked.cbegin(), invoked.cend(),
                                             filter->m_identity) != invoked.cend())
                        continue;
                    invoked.append(filter->m_identity);
                    const bool consumed = callback(static_cast<Filter *>(filter));
                    if (!*alive) [[unlikely]]
                        return true;
                    if (consumed) {
                        filtered = true;
                        break;
                    }
                }
                if (--m_depth == 0)
                    m_filters.removeAll(nullptr);
                return filtered;
            }

            // Returns whether no filter is registered, counting tombstones as registered.
            [[nodiscard]] bool isEmpty() const {
                return m_filters.isEmpty();
            }

            // Returns whether no dispatch is active and no filter is registered.
            [[nodiscard]] bool isIdleAndEmpty() const {
                return m_depth == 0 && m_filters.isEmpty();
            }

        private:
            QList<Registration *> m_filters;
            int m_depth = 0;
            std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);

            Q_DISABLE_COPY_MOVE(EventDispatchState)
        };

    }

}

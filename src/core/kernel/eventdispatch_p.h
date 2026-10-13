// Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
// SPDX-License-Identifier: Apache-2.0

#ifndef EVENTDISPATCH_P_H
#define EVENTDISPATCH_P_H

//
//  W A R N I N G !!!
//  -----------------
//
// This file is not part of the QWindowKit API. It is used purely as an
// implementation detail. This header file may change from version to
// version without notice, or may even be removed.
//

#include <algorithm>
#include <memory>
#include <utility>

#include <QtCore/QList>
#include <QtCore/QVarLengthArray>

namespace QWK {

    namespace Private {

        // Registration, nested iteration and lifetime state shared by NativeEventDispatcher
        // and SharedEventDispatcher. The owner pointer of a filter is the member specified by
        // the owner argument, therefore one filter object can be registered with one native and
        // one shared dispatcher independently.
        template <class Filter>
        class EventDispatchState {
        public:
            EventDispatchState() = default;

            // Appends the filter. Rejects a null filter and a filter that already has an owner.
            template <class Dispatcher>
            void install(Filter *filter, Dispatcher *dispatcher, Dispatcher *Filter::*owner) {
                if (!filter || filter->*owner)
                    return;
                m_filters.append(filter);
                filter->*owner = dispatcher;
            }

            // Removes the filter if it is registered here. During a dispatch, the entry becomes
            // a null tombstone, which keeps the indexes of all active frames valid.
            template <class Dispatcher>
            void remove(Filter *filter, Dispatcher *Filter::*owner) {
                const qsizetype index = m_filters.indexOf(filter);
                if (index < 0)
                    return;
                if (m_depth > 0)
                    m_filters[index] = nullptr;
                else
                    m_filters.removeAt(index);
                filter->*owner = nullptr;
            }

            // Marks the owning dispatcher as destroyed and detaches all filters. The owning
            // dispatcher calls this function in its destructor.
            template <class Dispatcher>
            void detach(Dispatcher *Filter::*owner) {
                *m_alive = false;
                for (Filter *filter : std::as_const(m_filters)) {
                    if (filter)
                        filter->*owner = nullptr;
                }
            }

            // Invokes the callback for each filter until a callback returns true. Returns true
            // if a callback consumed the event or destroyed the owning dispatcher, and false
            // otherwise.
            template <class Callback>
            bool dispatch(Callback callback) {
                // A callback may install or remove filters, including itself, and may re-enter
                // this function. Iteration therefore uses indexes and reads the size on every
                // step. Removals leave tombstones until the outermost frame returns. A filter
                // installed during a dispatch takes part in the same dispatch. A list iterator
                // or element reference is never kept across a callback, because the callback
                // may reallocate the list.
                //
                // A filter that is removed and installed again during a dispatch is appended
                // behind the current index. Each dispatch invokes a filter at most once, because
                // a filter that installs itself again on every invocation otherwise prevents the
                // dispatch from terminating.
                //
                // A callback may destroy the owning dispatcher, and a new dispatcher may be
                // constructed at the same address immediately. The liveness token belongs to one
                // dispatcher lifetime instead of an address. After the owner is destroyed, this
                // function returns without accessing any member and reports the event as
                // consumed, because the caller must not continue through its destroyed context.
                const auto alive = m_alive;
                ++m_depth;
                bool filtered = false;
                QVarLengthArray<Filter *, 8> invoked;
                for (qsizetype i = 0; i < m_filters.size(); ++i) {
                    Filter *filter = m_filters.at(i);
                    if (!filter ||
                        std::find(invoked.cbegin(), invoked.cend(), filter) != invoked.cend())
                        continue;
                    invoked.append(filter);
                    const bool consumed = callback(filter);
                    if (!*alive)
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
            bool isEmpty() const {
                return m_filters.isEmpty();
            }

            // Returns whether no dispatch is active and no filter is registered.
            bool isIdleAndEmpty() const {
                return m_depth == 0 && m_filters.isEmpty();
            }

        private:
            QList<Filter *> m_filters;
            int m_depth = 0;
            std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);

            Q_DISABLE_COPY(EventDispatchState)
        };

    }

}

#endif // EVENTDISPATCH_P_H

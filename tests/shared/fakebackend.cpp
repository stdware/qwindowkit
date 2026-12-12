/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#include "fakebackend.h"

namespace QwkTest {

    FakeBackend::~FakeBackend() {
        detach();
        ++fakeState->log.destroyed;
    }

    FakeBackendGuard::FakeBackendGuard() : selection(fakeBackendDescriptor) {
        Q_ASSERT(!fakeState);
        fakeState = this;
    }
    FakeBackendGuard::~FakeBackendGuard() {
        fakeState = nullptr;
    }

}

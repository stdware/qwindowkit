# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# Ordered scenarios for test registration, stage validation and CI coverage checks.
set(QWK_COMPONENT_CASES present default core missing-required unknown-required optional
    quiet-missing repeat optional-qt-missing)
set(QWK_RECONFIGURE_STAGES prepare build_core build_widgets build_quick all core widgets quick restored)

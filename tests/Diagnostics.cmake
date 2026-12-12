# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

include_guard(GLOBAL)

# Use the same expressions as the streaming CI runner. Only a complete MSBuild summary
# line is exempt. The former substring replacement also omitted QWARN from local checks.
function(qwk_check_no_warnings _label _output)
    file(READ "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/diagnostics.json" _rules)
    string(JSON _pattern GET "${_rules}" pattern)
    string(JSON _summary GET "${_rules}" summary)
    string(TOLOWER "${_output}" _text)
    if(_text MATCHES "${_pattern}")
        # Separate neighboring lines so that consecutive summaries have independent delimiters.
        string(REPLACE "\r" "\n" _text "${_text}")
        string(REPLACE "\n" "\n\n" _text "${_text}")
        string(REGEX REPLACE "\n${_summary}\n" "\n" _text "\n${_text}\n")
        if(_text MATCHES "${_pattern}")
            message(FATAL_ERROR "${_label} reported a warning\n--- output ---\n${_output}")
        endif()
    endif()
endfunction()

# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

# The forwarding headers also expose private cross-module includes in the build tree.
moduleDir = QWK$$QWK_MODULE
headerDir = $$QWK_OUT/include/$$moduleDir
!mkpath($$headerDir/private): error("Cannot create $$headerDir")
publicHeaders.path = $$QWK_PREFIX/include/QWindowKit/$$moduleDir
for(header, HEADERS) {
    dest = $$headerDir
    contains(header, .*_p\\.h$): dest = $$headerDir/private
    else: publicHeaders.files += $$header
    forward = "$${LITERAL_HASH}include \"$${_PRO_FILE_PWD_}/$$header\""
    !write_file($$dest/$$basename(header), forward): error("Cannot forward $$header")
}
INSTALLS += publicHeaders

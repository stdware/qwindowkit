# Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
# SPDX-License-Identifier: Apache-2.0

for(module, QWK_LINKS) {
    library = $$QWK_OUT/lib/$$qwkLibrary($$module)
    LIBS += $$quote($$library)
    PRE_TARGETDEPS += $$quote($$library)
    DEFINES += $$qwkStaticDefinition($$module)
}
# The inline Windows border drawing code also has direct imports in the UI libraries.
for(lib, QWK_SYSTEM): LIBS += -l$$lib
equals(QWK_MODULE, Core)|qwk_static {
    for(framework, QWK_FRAMEWORKS): LIBS += -framework $$framework
}

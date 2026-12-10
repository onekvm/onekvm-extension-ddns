SUMMARY = "OneKVM dynamic DNS service extension"
HOMEPAGE = "https://github.com/onekvm/onekvm-extension-ddns"
LICENSE = "GPL-3.0-only"
LIC_FILES_CHKSUM = "file://LICENSE;md5=1ebbd3e34237af26da5dc08a4e440464"
PR = "r2"

ONEKVM_COMPONENT_GIT_URI ??= "git://github.com/onekvm/onekvm-extension-ddns.git;protocol=https;branch=main"
ONEKVM_COMPONENT_SRCREV ??= ""
SRC_URI = "${ONEKVM_COMPONENT_GIT_URI}"
SRCREV = "${ONEKVM_COMPONENT_SRCREV}"

inherit onekvm-extension

DEPENDS += "json-c"

ONEKVM_EXTENSION_ID = "ddns"
ONEKVM_EXTENSION_API_VERSION = "2"
ONEKVM_EXTENSION_MANIFEST_TEMPLATE = "${S}/manifest.json.in"

# ddns-go is a separate recipe. externalsrc on this tree must not skip its fetch.
RDEPENDS:${PN} += "ddns-go (>= 6.17.7) onekvm-ddns-go-storage-transaction onekvm-extension-dedicated-account"

# The controller is compiled directly; its install-only Makefile has no clean.
do_configure[noexec] = "1"

do_compile() {
    install -d ${B}/bin
    ${CXX} ${CXXFLAGS} -I${STAGING_INCDIR} \
        ${S}/src/main.cpp ${STAGING_LIBDIR}/libjson-c.a -lm ${LDFLAGS} \
        -o ${B}/bin/onekvm-ddns-controller
}

do_install() {
    oe_runmake -C ${S} install \
        CONTROLLER_BINARY=${B}/bin/onekvm-ddns-controller \
        RUNTIME_BINARY= \
        DESTDIR=${D} PREFIX=${ONEKVM_EXTENSION_ROOT} BINDIR=${bindir} \
        VERSION=${PV} ARCH=${TARGET_ARCH}
}

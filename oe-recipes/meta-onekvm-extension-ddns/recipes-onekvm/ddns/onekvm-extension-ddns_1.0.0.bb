SUMMARY = "OneKVM dynamic DNS service extension"
HOMEPAGE = "https://github.com/jeessy2/ddns-go"
LICENSE = "GPL-3.0-only & MIT"
LIC_FILES_CHKSUM = "\
    file://LICENSE;md5=1ebbd3e34237af26da5dc08a4e440464 \
"
PR = "r1"

GO_IMPORT = "github.com/jeessy2/ddns-go/v6"
GO_INSTALL = "${GO_IMPORT}"

ONEKVM_COMPONENT_GIT_URI ??= "git://github.com/onekvm/onekvm-extension-ddns.git;protocol=https;branch=main"
ONEKVM_COMPONENT_SRCREV ??= ""
SRC_URI = "\
    ${ONEKVM_COMPONENT_GIT_URI};name=extension;destsuffix=extension \
    git://github.com/jeessy2/ddns-go.git;protocol=https;nobranch=1;name=upstream;destsuffix=${GO_SRCURI_DESTSUFFIX} \
"
SRCREV_extension = "${ONEKVM_COMPONENT_SRCREV}"
SRCREV_upstream = "3a3180b88276523c19789f073056515119c953ad"
SRCREV_FORMAT = "extension_upstream"
S = "${UNPACKDIR}/extension"

include onekvm-extension-ddns-go-mods.inc

inherit go-mod go-mod-update-modules onekvm-extension

DEPENDS += "json-c"
CGO_ENABLED = "0"
GOBUILDFLAGS:remove = "-buildmode=pie"
GOWORK = "off"
GOTOOLCHAIN = "local"
export GOWORK
export GOTOOLCHAIN

ONEKVM_EXTENSION_ID = "ddns"
ONEKVM_EXTENSION_API_VERSION = "2"
ONEKVM_EXTENSION_MANIFEST_TEMPLATE = "${S}/manifest.json.in"

PACKAGES = "${PN}-dbg ddns-go ${PN}"
FILES:${PN} = "\
    ${ONEKVM_EXTENSION_ROOT}/bin/onekvm-ddns-controller \
    ${ONEKVM_EXTENSION_ROOT}/manifest.json \
    ${ONEKVM_EXTENSION_ROOT}/web \
"
FILES:ddns-go = "${ONEKVM_EXTENSION_ROOT}/bin/ddns-go"
RDEPENDS:${PN} += "ddns-go"
RREPLACES:ddns-go += "${PN}-runtime (<= 1.0.0-r0)"
RCONFLICTS:ddns-go += "${PN}-runtime (<= 1.0.0-r0)"

do_compile() {
    install -d ${B}/bin
    ${CXX} ${CXXFLAGS} -I${STAGING_INCDIR} \
        ${S}/src/main.cpp ${STAGING_LIBDIR}/libjson-c.a -lm ${LDFLAGS} \
        -o ${B}/bin/onekvm-ddns-controller

    cd ${S}/src/${GO_IMPORT}
    ${GO} build ${GOBUILDFLAGS} -o ${B}/bin/ddns-go .
}
do_compile[dirs] = "${B}"

do_install() {
    oe_runmake -C ${S} install \
        CONTROLLER_BINARY=${B}/bin/onekvm-ddns-controller \
        RUNTIME_BINARY=${B}/bin/ddns-go \
        DESTDIR=${D} PREFIX=${ONEKVM_EXTENSION_ROOT} \
        VERSION=${PV} ARCH=${TARGET_ARCH}
}

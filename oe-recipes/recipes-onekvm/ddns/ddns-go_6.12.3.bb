SUMMARY = "Dynamic DNS client"
DESCRIPTION = "ddns-go automatically updates DNS records for the device's public addresses."
HOMEPAGE = "https://github.com/jeessy2/ddns-go"
SECTION = "networking"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://src/${GO_IMPORT}/LICENSE;md5=e96f9cb726d3f35a7e7c9ccb0622ed9f"
PR = "r0"

GO_IMPORT = "github.com/jeessy2/ddns-go/v6"
GO_INSTALL = "${GO_IMPORT}"
GO_LINKSHARED = ""

# Kept out of onekvm-extension-ddns so a debug worktree does not delete this fetch.
SRC_URI = "git://github.com/jeessy2/ddns-go.git;protocol=https;nobranch=1;destsuffix=${GO_SRCURI_DESTSUFFIX}"
SRCREV = "3a3180b88276523c19789f073056515119c953ad"

include onekvm-extension-ddns-go-mods.inc
include onekvm-extension-ddns-licenses.inc

inherit go-mod go-mod-update-modules

CGO_ENABLED = "0"
GOBUILDFLAGS:remove = "-buildmode=pie"
GOWORK = "off"
GOTOOLCHAIN = "local"
export GOWORK
export GOTOOLCHAIN

do_install() {
    install -d ${D}${bindir}
    install -m 0755 ${B}/${GO_BUILD_BINDIR}/ddns-go ${D}${bindir}/ddns-go
}

FILES:${PN} = "${bindir}/ddns-go"
RREPLACES:${PN} += "onekvm-extension-ddns-runtime (<= 1.0.0-r0)"
RCONFLICTS:${PN} += "onekvm-extension-ddns-runtime (<= 1.0.0-r0)"
INSANE_SKIP:${PN} += "already-stripped"

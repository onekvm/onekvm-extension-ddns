PV = "6.17.7"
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
GO_EXTRA_LDFLAGS += "-X main.version=v6.17.7"

# Kept out of onekvm-extension-ddns so a debug worktree does not delete this fetch.
SRC_URI = "git://github.com/jeessy2/ddns-go.git;protocol=https;nobranch=1;destsuffix=${GO_SRCURI_DESTSUFFIX}"
SRC_URI += "file://0001-save-OneKVM-config-in-a-userdata-transaction.patch;patchdir=${S}/src/${GO_IMPORT}"
SRC_URI += "file://0002-start-Callback-scheduling-without-public-DNS.patch;patchdir=${S}/src/${GO_IMPORT}"
SRCREV = "7aad574de4ba1e4646f07648a38235d34bab6648"

include ddns-go-go-mods.inc
include ddns-go-licenses.inc

inherit go-mod go-mod-update-modules onekvm-go-license-review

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
RPROVIDES:${PN} += "onekvm-ddns-go-storage-transaction"
RREPLACES:${PN} += "onekvm-extension-ddns-runtime (<= 1.0.0-r0)"
RCONFLICTS:${PN} += "onekvm-extension-ddns-runtime (<= 1.0.0-r0)"
INSANE_SKIP:${PN} += "already-stripped"

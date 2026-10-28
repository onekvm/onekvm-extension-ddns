# OpenEmbedded layer

This layer packages the DDNS extension for OneKVM. The integrating distro must
set `ONEKVM_COMPONENT_SRCREV`; the ddns-go revision remains independently
pinned by the recipe. The layer supports `wrynose` and depends on `onekvm`.

The pinned upstream runtime is 6.17.7. Its version is independent of the
extension package version.
After changing the upstream revision, regenerate the module and license
metadata with `bitbake -c update_modules ddns-go`.

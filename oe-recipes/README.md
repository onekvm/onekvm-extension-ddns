# OpenEmbedded layer

This layer packages the DDNS extension for OneKVM. The integrating distro must
set `ONEKVM_COMPONENT_SRCREV`; the ddns-go revision remains independently
pinned by the recipe. The layer supports `wrynose` and depends on `onekvm`.

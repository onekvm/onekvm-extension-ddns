#!/bin/sh
set -eu
binary=$1
test_root=${TMPDIR:-/tmp}/onekvm-ddns-$$
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
mkdir -p "$test_root/config" "$test_root/data"
printf '%s\n' '{"service_enabled":true,"provider":"cloudflare","dns_id":"","dns_secret":"","domains":"","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
run() { ONEKVM_EXTENSION_CONFIG="$test_root/config" ONEKVM_EXTENSION_DATA="$test_root/data" "$binary" --controller; }
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"type":"remove_all"'
printf '%s\n' '{"service_enabled":true,"provider":"cloudflare","dns_id":"","dns_secret":"cf-token","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"name":"ddns_go"'
printf '%s' '{"event":"disable","extension_id":"ddns","enabled":false}' | run | grep -q '"type":"remove_all"'
printf '%s' '{"event":"invoke","extension_id":"ddns","enabled":true,"method":"status"}' | run | grep -q '"ready":true'
ONEKVM_EXTENSION_CONFIG="$test_root/config" "$binary" --health
mkdir -p "$test_root/bin"
cp "$binary" "$test_root/bin/onekvm-ddns-controller"
cat >"$test_root/bin/ddns-go" <<'EOF'
#!/bin/sh
printf '%s\n' "$@" >"$ONEKVM_EXTENSION_DATA/args"
EOF
chmod 0755 "$test_root/bin/ddns-go"
ONEKVM_EXTENSION_CONFIG="$test_root/config" ONEKVM_EXTENSION_DATA="$test_root/data" "$test_root/bin/onekvm-ddns-controller" --run
grep -q -- "-noweb" "$test_root/data/args"
grep -q 'name: cloudflare' "$test_root/data/ddns-go.yaml"
grep -q 'kvm.example.com' "$test_root/data/ddns-go.yaml"
[ "$(stat -c '%a' "$test_root/data/ddns-go.yaml")" = 600 ]
